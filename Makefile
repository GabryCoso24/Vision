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

# File di output
KERNEL_ELF = $(BUILD_DIR)/kernel.elf
ISO_FILE = VisionOS.iso

# Obiettivi
.PHONY: all clean run

all: $(ISO_FILE)

# Compila i file sorgente in oggetti
$(BUILD_DIR)/%.o: $(KERNEL_DIR)/%.c
	@mkdir -p $(BUILD_DIR)
	@echo "Compilazione $<..."
	@$(CC) $(CFLAGS) -c $< -o $@

# Link del kernel con tutti gli oggetti
$(KERNEL_ELF): $(KERNEL_OBJS)
	@echo "Linking kernel con $(words $(KERNEL_OBJS)) moduli..."
	@$(LD) $(LDFLAGS) $(KERNEL_OBJS) -o $@
	@echo "Verifica multiboot..."
	@if grub-file --is-x86-multiboot $(KERNEL_ELF); then \
		echo "Kernel multiboot valido!"; \
	else \
		echo "ERRORE: Il kernel non è un file multiboot valido!"; \
		exit 1; \
	fi

# Crea ISO
$(ISO_FILE): $(KERNEL_ELF)
	@mkdir -p $(ISO_DIR)/boot/grub
	@echo "Preparazione ISO..."
	@cp $(KERNEL_ELF) $(ISO_DIR)/boot/
	@echo "set timeout=5" > $(ISO_DIR)/boot/grub/grub.cfg
	@echo "set default=0" >> $(ISO_DIR)/boot/grub/grub.cfg
	@echo "" >> $(ISO_DIR)/boot/grub/grub.cfg
	@echo "menuentry \"VisionOS\" {" >> $(ISO_DIR)/boot/grub/grub.cfg
	@echo "    multiboot /boot/kernel.elf" >> $(ISO_DIR)/boot/grub/grub.cfg
	@echo "    boot" >> $(ISO_DIR)/boot/grub/grub.cfg
	@echo "}" >> $(ISO_DIR)/boot/grub/grub.cfg
	@echo "Creazione ISO..."
	@grub-mkrescue -o $(ISO_FILE) $(ISO_DIR) 2>/dev/null

# Esegui con QEMU
run: $(ISO_FILE)
	@echo "Avvio in QEMU..."
	@qemu-system-x86_64 -cdrom $(ISO_FILE)

# Pulisci i file di build
clean:
	@echo "Pulizia..."
	@rm -rf $(BUILD_DIR)/* $(ISO_FILE)

# Mostra dettagli di debug per aiutare nella risoluzione dei problemi
debug:
	@echo "Sorgenti: $(KERNEL_SRCS)"
	@echo "Oggetti: $(KERNEL_OBJS)"
