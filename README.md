# Vision OS - Bare Metal Kernel

A minimal but complete x86_64 operating system kernel written in C, featuring a bootloader integration with GRUB, terminal driver, keyboard support with multiple layouts, and a command-line interface.

## Features

- **Multiboot Compliant**: Boots via GRUB bootloader on any UEFI/BIOS system
- **VGA Terminal Driver**: 80x25 text mode with color support
- **Multi-Layout Keyboard**: Support for US, Italian, French, German, and Spanish layouts
- **Command-Line Interface**: Full CLI with system commands and file operations
- **Virtual Filesystem**: Basic filesystem abstraction layer
- **Memory Management**: Kernel allocator for dynamic memory
- **UTF-8 Support**: Basic Unicode text handling
- **File Editor**: Built-in text editor for file editing

## Technical Specifications

| Aspect | Details |
|--------|---------|
| **Architecture** | x86_64 (32-bit protected mode) |
| **Bootloader** | GRUB 2 (Multiboot 1) |
| **Language** | C (99 standard) |
| **Toolchain** | i686-elf or x86_64-elf cross-compiler |
| **Display** | VGA text mode (80x25, 16 colors) |
| **Keyboard** | PS/2 compatible |
| **Memory** | Dynamic kernel heap with allocator |

## Project Structure

```
Vision/
├── kernel/              # Kernel source code
│   ├── *.c             # Source implementation files
│   ├── include/        # Header files
│   │   ├── terminal.h  # VGA terminal driver
│   │   ├── keyboard.h  # PS/2 keyboard driver
│   │   ├── commands.h  # CLI command system
│   │   ├── filesystem.h # Virtual filesystem
│   │   ├── string.h    # String utilities
│   │   ├── kmalloc.h   # Memory allocator
│   │   ├── utf8.h      # UTF-8 text handling
│   │   └── editor.h    # Built-in editor
│   └── linker.ld       # Linker script for kernel
├── boot/               # Bootloader configuration
│   └── grub.cfg        # GRUB configuration
├── iso/                # ISO image build output
├── build/              # Object files and artifacts
├── Makefile            # Build automation
├── build.sh            # Build script
├── install_deps.sh     # Dependency installer
└── README.md           # This file
```

## Prerequisites

### Linux (Recommended)
```bash
# Install cross-compilation toolchain
sudo apt-get install build-essential cmake binutils-common

# For Fedora/RHEL:
sudo dnf install gcc binutils

# For Alpine:
apk add build-base

# Install x86_64-elf compiler
sudo apt-get install gcc-x86-64-elf

# Install GRUB tools and xorriso
sudo apt-get install grub-common grub-efi-amd64-bin xorriso

# For QEMU emulation (optional but recommended)
sudo apt-get install qemu-system-x86
```

### Windows
- Use WSL2 (Windows Subsystem for Linux) with Ubuntu
- Follow Linux instructions above within WSL

### macOS
```bash
# Install via Homebrew
brew install i686-elf-gcc
brew install xorriso
brew install qemu
```

## Building

### Automatic Build
```bash
# Run the automated build script
./build.sh
```

### Manual Build
```bash
# Create build directory
mkdir -p build iso/boot/grub

# Compile kernel modules
x86_64-elf-gcc -ffreestanding -O2 -Wall -Wextra -m32 \
  -I./kernel -c kernel/kernel.c -o build/kernel.o
x86_64-elf-gcc -ffreestanding -O2 -Wall -Wextra -m32 \
  -I./kernel -c kernel/terminal.c -o build/terminal.o
x86_64-elf-gcc -ffreestanding -O2 -Wall -Wextra -m32 \
  -I./kernel -c kernel/keyboard.c -o build/keyboard.o
# ... (compile other source files similarly)

# Link kernel
x86_64-elf-ld -m elf_i386 -T kernel/linker.ld build/*.o -o build/kernel.elf

# Validate Multiboot header
grub-file --is-x86-multiboot build/kernel.elf

# Create ISO image
cp build/kernel.elf iso/boot/
grub-mkrescue -o VisionOS.iso iso/
```

### Using Make
```bash
# Build everything
make

# Build and run in QEMU
make run

# Clean build artifacts
make clean

# Debug information
make debug
```

## Running

### QEMU Emulator (Recommended for testing)
```bash
# Run ISO in QEMU (graphical mode)
qemu-system-x86_64 -cdrom VisionOS.iso

# Run with more RAM
qemu-system-x86_64 -cdrom VisionOS.iso -m 512

# Run in serial console only (no graphics)
qemu-system-x86_64 -cdrom VisionOS.iso -nographic
```

### Physical Hardware
1. Write ISO to USB drive:
   ```bash
   sudo dd if=VisionOS.iso of=/dev/sdX bs=4M
   ```
2. Boot from USB drive via BIOS/UEFI boot menu

### VirtualBox
1. Create new VM with:
   - Choose "Do not add a virtual hard disk"
   - Save VM
2. Select Optical Drive and mount `VisionOS.iso`
3. Boot VM

## Command Reference

### System Information
| Command | Usage | Description |
|---------|-------|-------------|
| `help` | `help` | Show all available commands |
| `uname` | `uname` | Display system information |
| `version` | `version` | Show kernel version |
| `stats` | `stats` | Display system statistics |
| `clear` | `clear` | Clear terminal screen |

### File Operations
| Command | Usage | Description |
|---------|-------|-------------|
| `ls` | `ls [DIR]` | List directory contents |
| `pwd` | `pwd` | Print working directory |
| `cd` | `cd DIR` | Change directory |
| `mkdir` | `mkdir NAME` | Create directory |
| `touch` | `touch FILE` | Create empty file |
| `cat` | `cat FILE` | Display file contents |
| `edit` | `edit FILE` | Edit file (Ctrl+Q to quit) |

### Utilities
| Command | Usage | Description |
|---------|-------|-------------|
| `echo` | `echo TEXT` | Print text to terminal |
| `man` | `man COMMAND` | Show manual for command |
| `layout` | `layout [NAME]` | Show/change keyboard layout |

### Keyboard Layouts
- `us` - United States (QWERTY)
- `it` - Italian (QWERTY)
- `fr` - French (AZERTY)
- `de` - German (QWERTZ)
- `es` - Spanish (ISO)

## Code Examples

### Hello, World!
```bash
echo Hello World!
```

### File Operations
```bash
mkdir mydir
cd mydir
touch myfile.txt
edit myfile.txt
cat myfile.txt
pwd
ls
```

### Keyboard Layout Change
```bash
layout it
echo Ciao mondo!
```

## Architecture Overview

### Boot Process
1. GRUB bootloader loads kernel.elf
2. Multiboot header validated
3. `_start()` entry point initializes kernel
4. `kernel_main()` sets up all subsystems
5. Command prompt presented to user

### Key Subsystems

**Terminal Driver** (`terminal.c/h`)
- Direct VGA memory access (0xB8000)
- Cursor control via VGA registers
- Line wrapping and scrolling
- Color support (16 colors)

**Keyboard Driver** (`keyboard.c/h`)
- PS/2 scancode translation
- Multi-layout support
- Key mapping tables per layout
- UTF-8 character output

**Command Interpreter** (`commands.c/h`)
- Command parsing and dispatch
- Built-in command implementations
- Filesystem integration
- Text editor invocation

**Memory Management** (`kmalloc.c/h`)
- Simple heap allocator
- Malloc/free equivalents
- Basic fragmentation handling

**Filesystem** (`filesystem.c/h`)
- Virtual file abstraction
- Directory navigation
- File R/W operations
- Path management

## Development

### Adding New Commands

Edit `kernel/commands.c`:

```c
// 1. Implement handler function
void my_command_handler(const char* args) {
    print("My command executed!\n");
}

// 2. Add to execute_command dispatch
} else if (strcmp(cmd, "mycommand") == 0) {
    my_command_handler(args);
}

// 3. Update help text in show_help()
print(" - mycommand : description\n");
```

### Code Quality

All code follows these guidelines:
- English documentation and comments
- Doxygen-compatible function documentation
- POSIX C99 standard compliance
- No external dependencies (bare metal)
- Consistent indentation (4 spaces)

## Known Limitations

- Single-core execution only
- No interrupts beyond basic PS/2
- No disk I/O (simulated filesystem only)
- Limited to 32-bit addressing per architecture
- VGA text mode only
- No network support
- No multitasking/preemption

## Roadmap

- [ ] Interrupt handling (IRQ/IDT)
- [ ] Proper memory paging
- [ ] Real filesystem support
- [ ] Process management
- [ ] Shell scripting support
- [ ] More keyboard layouts
- [ ] Graphics mode support
- [ ] USB support

## License

This project is provided as-is for educational purposes.

## References

- [Multiboot Specification](https://www.gnu.org/software/grub/manual/multiboot/multiboot.html)
- [OSDev.org](https://osdev.org) - Operating Systems Development
- [x86 Assembly Language Reference](https://www.felixcloutier.com/x86/)
- [Intel x86 ISA Manual](https://software.intel.com/content/www/us/en/develop/articles/intel-sdm.html)

## Author

Vision OS - Bare Metal Kernel Project

## Troubleshooting

### Compilation Errors
- Ensure cross-compiler is installed: `x86_64-elf-gcc --version`
- Check linker script path in Makefile
- Verify include paths are correct

### Boot Issues
- Ensure QEMU is installed: `qemu-system-x86_64 --version`
- Check ISO creation completed successfully
- Try different QEMU settings (RAM, CPU flags)

### No Output
1. Verify VGA terminal initialization
2. Check keyboard controller is responding
3. Try graphical and serial console modes

## Support & Contributions

For issues, improvements, or questions about Vision OS development:
1. Review the code documentation
2. Check existing issues/PRs
3. Submit detailed bug reports with reproduction steps
4. Follow code style guidelines when contributing
