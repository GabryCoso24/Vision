# Makefile per VisionOS

# Configurazione del compilatore
CC = x86_64-elf-gcc
LD = x86_64-elf-ld
CFLAGS = -ffreestanding -O2 -Wall -Wextra -m32 -I$(KERNEL_DIR)
LDFLAGS = -m elf_i386 -T kernel/linker.ld -nostdlib

# Directory
BUILD_DIR = build
ISO_DIR = iso
KERNEL_DIR = kernel

# Trova tutti i file sorgente
KERNEL_SRCS = $(wildcard $(KERNEL_DIR)/*.c)
# Genera nomi dei file oggetto corrispondenti
KERNEL_OBJS = $(patsubst $(KERNEL_DIR)/%.c,$(BUILD_DIR)/%.o,$(KERNEL_SRCS))
