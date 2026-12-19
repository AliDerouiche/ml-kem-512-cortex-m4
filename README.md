# ML-KEM-512 sur Cortex-M4 (STM32F4) — Projet bare-metal

## Contenu
Implementation de reference NIST/pq-crystals (Kyber/ML-KEM), adaptee pour
tourner en bare-metal sur STM32F4 (Cortex-M4), sans OS ni libc.

- `src/kem.c, indcpa.c, polyvec.c, poly.c, ntt.c, cbd.c, reduce.c, verify.c,
  fips202.c, symmetric-shake.c` : code de reference NIST/pq-crystals (Kyber),
  inchange, parametre en KYBER_K=2 (ML-KEM-512).
- `src/randombytes.c` : PRNG deterministe (xorshift32) — **NON securise**,
  remplace uniquement pour permettre la compilation bare-metal (pas d'OS =
  pas de /dev/urandom). A REMPLACER par une vraie source d'entropie (RNG
  hardware STM32) avant tout usage cryptographique reel. Suffisant pour
  mesurer taille de code / cycles CPU.
- `src/string.c` : implementation minimale de memcpy (pas de libc en mode
  -nostdlib).
- `src/uart.c/h` : driver UART minimal (USART1, PA9, 9600 bauds) pour
  afficher les resultats.
- `src/cycles.h` : lecture du compteur de cycles materiel Cortex-M4 (DWT->CYCCNT).
- `src/startup.c`, `src/linker.ld` : demarrage bare-metal + mapping memoire
  STM32F407 (1MB flash / 128KB RAM utilises sur les 192KB disponibles).
- `src/main.c` : appelle crypto_kem_keypair(), mesure les cycles, affiche
  tailles de cles + premiers octets de la cle publique via UART.

## Compiler
```
arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -O2 -g -ffreestanding -nostdlib \
  -Isrc -DKYBER_K=2 -T src/linker.ld -nostdlib -o firmware.elf \
  src/startup.c src/main.c src/string.c src/randombytes.c src/uart.c \
  src/kem.c src/indcpa.c src/polyvec.c src/poly.c src/ntt.c src/cbd.c \
  src/reduce.c src/verify.c src/fips202.c src/symmetric-shake.c
```
(deja teste et fonctionnel avec ces commandes exactement)

## Tester rapidement (QEMU, validation fonctionnelle uniquement)
```
qemu-system-arm -M netduinoplus2 -kernel firmware.elf -serial stdio -nographic
```
Attendu : tailles de cles 800 (pk) / 1632 (sk) octets — valeurs exactes
de la spec ML-KEM-512. Note: QEMU n'a pas de compteur de cycles, donc
"Cycles CPU consommes" affichera 0 ici. C'est normal.

## Tester avec cycles reels (Renode)
Dans le monitor Renode :
```
mach create "mlkem"
machine LoadPlatformDescription @platforms/boards/stm32f4_discovery-kit.repl
sysbus LoadELF @<chemin>/firmware.elf
showAnalyzer sysbus.usart1
start
```
Une fenetre UART doit afficher les memes resultats, mais avec un vrai
nombre de cycles CPU cette fois (Renode modelise le DWT).

## Prochaines etapes (optimisation)
Le code actuel = implementation de REFERENCE NIST, non optimisee (le point
de depart, ton "baseline avant optimisation"). Prochaines etapes:
1. Mesurer/noter le nombre de cycles actuel comme reference.
2. Remplacer les allocations statiques inutiles, passer les gros buffers
   par pointeur plutot que par copie.
3. Profiler quelles fonctions (probablement ntt.c) dominent le temps CPU.
4. Optimiser ces points chauds (deroulage de boucles, reduction de copies).
5. Comparer avant/apres, et avec les chiffres publies par le projet pqm4.

## Baseline mesuré (implementation de reference NIST, non optimisee)
Mesure sur Renode (STM32F4 Discovery emule @ 168MHz, DWT ajoute manuellement — voir plus bas):

| Metrique          | Valeur    |
|--------------------|-----------|
| Cycles keygen total | 1 168 523 |
| RAM utilisee        | 2.4 KB    |
| Flash utilisee       | 11.4 KB   |

## Profilage detaille (nouveau)
main.c appelle maintenant indcpa_keypair_derand() qui est instrumentee: elle
affiche via UART le nombre de cycles consommes par chaque etape (hash_g,
gen_a, echantillonnage du bruit, NTT, multiplication matricielle,
add/reduce, serialisation). Ca permet d'identifier precisement quelle etape
optimiser en premier, plutot que de deviner.

## Charger DWT dans Renode (necessaire pour avoir de vrais cycles, sinon 0)
Le composant DWT n'est pas inclus par defaut dans stm32f4_discovery-kit.repl,
il faut l'ajouter manuellement AVANT sysbus LoadELF:

```
mach create "mlkem"
machine LoadPlatformDescription @platforms/boards/stm32f4_discovery-kit.repl
machine LoadPlatformDescriptionFromString "dwt: Miscellaneous.DWT @ sysbus 0xE0001000 { frequency: 168000000 }"
sysbus LoadELF @<chemin>/firmware.elf
showAnalyzer sysbus.usart1
start
```

## Comparaison -O2 vs -O3 (deux firmwares fournis)
Deux binaires prets a tester dans Renode, tous les deux valides
fonctionnellement (memes octets de cle 5C 71 A9 89 F6 45 AB CC que la
baseline) :

- `firmware_O2_baseline.elf` : 11904 octets flash — celui deja mesure a
  1 173 331 cycles.
- `firmware_O3.elf` : 14384 octets flash (+21%) — cycles a mesurer dans
  Renode, deroule plus de boucles donc potentiellement plus rapide malgre
  la taille plus grande. A verifier avec un vrai chiffre.

ATTENTION: `-O3 -flto` ensemble PLANTENT le firmware (HardFault au demarrage)
— probablement une violation d'aliasing strict dans le code crypto que le
compilateur exploite de facon incorrecte avec ces flags combines. Ne pas
utiliser -flto sur ce projet sans investigation plus poussee.

## Charger firmware_O3.elf dans Renode
Meme procedure que d'habitude, juste remplacer le chemin de l'ELF:
```
mach create "mlkemO3"
machine LoadPlatformDescription @platforms/boards/stm32f4_discovery-kit.repl
machine LoadPlatformDescriptionFromString "dwt: Miscellaneous.DWT @ sysbus 0xE0001000 { frequency: 168000000 }"
sysbus LoadELF @<chemin>/firmware_O3.elf
showAnalyzer sysbus.usart1
start
```
