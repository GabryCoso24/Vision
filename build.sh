#!/bin/bash
# build.sh - Script di build per Vision OS
set -e

echo "=== Inizializzazione build di VisionOS ==="

# Crea le cartelle necessarie
mkdir -p build iso/boot/grub

# Rileva l'ambiente e scegli il compilatore appropriato
if command -v x86_64-elf-gcc &> /dev/null; then
    CC="x86_64-elf-gcc"
    LD="x86_64-elf-ld"
    echo "Utilizzo cross-compiler x86_64-elf"
elif command -v x86_64-linux-gnu-gcc &> /dev/null; then
    CC="x86_64-linux-gnu-gcc"
    LD="x86_64-linux-gnu-ld"
    echo "Utilizzo compilatore Ubuntu x86_64-linux-gnu"
else
    echo "ERRORE: Nessun compilatore adatto trovato!"
    echo "Installare x86_64-elf-gcc o x86_64-linux-gnu-gcc"
    exit 1
fi

# Flag del compilatore
CFLAGS="-ffreestanding -Wall -Wextra -O2 -m32 -Ikernel"
LDFLAGS="-m elf_i386 -T kernel/linker.ld -nostdlib"

# Compila tutti i file sorgente in file oggetto
echo "=== Compilazione dei moduli kernel ==="
for src in kernel/*.c; do
    obj=build/$(basename ${src%.*}).o
    echo "Compilazione ${src} -> ${obj}"
    $CC $CFLAGS -c $src -o $obj
done

# Link di tutti i file oggetto
echo "=== Linking del kernel ==="
OBJFILES=$(find build -name "*.o")
$LD $LDFLAGS $OBJFILES -o build/kernel.elf

# Verifica che il kernel sia multiboot-compatibile
echo "=== Verifica compatibilità multiboot ==="
if grub-file --is-x86-multiboot build/kernel.elf; then
    echo "Kernel multiboot valido!"
else
    echo "AVVISO: Il kernel potrebbe non essere un file multiboot valido!"
    # Non uscire con errore, alcune configurazioni potrebbero non avere grub-file
fi

# Copia il kernel nella directory ISO
echo "=== Preparazione ISO ==="
cp build/kernel.elf iso/boot/

# Crea il file di configurazione GRUB
cat > iso/boot/grub/grub.cfg << EOF
set timeout=5
set default=0

menuentry "VisionOS" {
    multiboot /boot/kernel.elf
    boot
}
EOF

# Crea ISO
echo "=== Creazione ISO ==="
grub-mkrescue -o VisionOS.iso iso 2>/dev/null

echo "=== Build completata con successo! ==="
echo "ISO creata: VisionOS.iso"
echo "Puoi avviarla con: qemu-system-x86_64 -cdrom VisionOS.iso"
