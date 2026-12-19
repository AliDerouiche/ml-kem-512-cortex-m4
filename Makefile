CC = arm-none-eabi-gcc
SRC = src/startup.c src/main.c src/string.c src/randombytes.c src/uart.c \
      src/kem.c src/indcpa.c src/polyvec.c src/poly.c src/ntt.c src/cbd.c \
      src/reduce.c src/verify.c src/fips202.c src/symmetric-shake.c

CFLAGS = -mcpu=cortex-m4 -mthumb -O2 -g -ffreestanding -nostdlib -Isrc -DKYBER_K=2
LDFLAGS = -T src/linker.ld -nostdlib

firmware.elf: $(SRC)
	$(CC) $(CFLAGS) $(LDFLAGS) -o firmware.elf $(SRC)

clean:
	rm -f firmware.elf
