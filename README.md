# Vision OS

Questa è una struttura base per un sistema operativo x86_64 con bootloader GRUB, kernel in C/C++ e I/O via CLI.

## Struttura cartelle

- boot/         → File GRUB e configurazione
- kernel/       → Sorgenti kernel (C/C++)
- iso/          → Output ISO avviabile
- build/        → Output di build temporanei

## Build

Per compilare:
1. Compila il kernel in ELF x86_64
2. Copia kernel.elf e grub.cfg in iso/
3. Crea ISO con grub-mkrescue

## Esempio comando build (Linux):
```
x86_64-elf-gcc -ffreestanding -c kernel/kernel.c -o build/kernel.o
x86_64-elf-ld -T kernel/linker.ld build/kernel.o -o build/kernel.elf
cp build/kernel.elf iso/boot/kernel.elf
grub-mkrescue -o VisionOS.iso iso
```

Su Windows puoi usare WSL o toolchain cross-compilata.

## Avvio
Avvia l'ISO con QEMU:
```
qemu-system-x86_64 -cdrom VisionOS.iso
```

## Note
- Il kernel fornito è minimale: stampa un messaggio e attende input tastiera.
- Per input tastiera reale serve gestire l'IRQ1 (non incluso in questo esempio base).
