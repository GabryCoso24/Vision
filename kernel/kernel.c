/**
 * @file kernel.c
 * @brief Vision OS Kernel Main Entry Point
 * 
 * This is the main kernel file that handles system initialization,
 * including Multiboot compliance, terminal setup, memory management,
 * and the main command-line interface loop.
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

// Include kernel module headers
#include "include/keyboard.h"
#include "include/terminal.h"
#include "include/string.h"
#include "include/utf8.h"
#include "include/commands.h"
#include "include/filesystem.h"
#include "include/kmalloc.h"

/**
 * Multiboot 1 Header Definitions
 * These constants comply with Multiboot 1 specification
 * Required for GRUB to recognize and boot the kernel
 */
#define MULTIBOOT_MAGIC 0x1BADB002
#define MULTIBOOT_FLAGS 0x00000003  // Align modules to 4KB and provide memory info
#define MULTIBOOT_CHECKSUM -(MULTIBOOT_MAGIC + MULTIBOOT_FLAGS)

/**
 * @brief Multiboot header placed in .multiboot section
 * This header is read by GRUB to validate the kernel image
 */
__attribute__((section(".multiboot")))
const uint32_t multiboot_header[] = {
    MULTIBOOT_MAGIC,
    MULTIBOOT_FLAGS,
    MULTIBOOT_CHECKSUM
};

// Global flag for Terronia mode (easter egg)
bool terronia_mode = false;

static void boot_delay(volatile uint32_t cycles) {
    while (cycles--) {
        __asm__ __volatile__("nop");
    }
}

/**
 * @brief Main kernel initialization and CLI loop
 * 
 * This function:
 * - Initializes the terminal (VGA output)
 * - Sets up memory management
 * - Initializes the filesystem
 * - Displays welcome message
 * - Runs the main command loop
 */
void kernel_main() {
    // Initialize VGA terminal for text output
    terminal_initialize();

    // Initialize kernel memory allocator
    kmem_init();

    // Initialize virtual filesystem
    fs_init();

    // Set default keyboard layout to Italian
    keyboard_set_layout(KB_LAYOUT_IT);
    
    // Display welcome banner
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK));
    print("=================================\n");
    print("      Vision OS v");
    print(VISION_VERSION);
    print("        \n");
    print("=================================\n\n");
    
    // Display startup message
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
    print("Booting modules");
    for (int i = 0; i < 3; i++) {
        boot_delay(4000000);
        print(".");
    }
    print("\n");
    print("System started successfully!\n");
    print("Current keyboard layout: ");
    print(keyboard_get_layout_name(keyboard_get_current_layout()));
    print("\nType 'help' to see available commands.\n> ");
    
    // Main command-line interface loop
    char buffer[80] = {0};
    int index = 0;
    
    while (1) {
        // Read character from keyboard (blocking)
        char c = read_key();
        unsigned char uc = (unsigned char)c;
        
        if (c == '\n') {
            // Execute command when user presses Enter
            print("\n");
            buffer[index] = '\0';
            
            // Parse and execute the command
            execute_command(buffer);
            
            // Reset buffer for next command
            print("> ");
            index = 0;
        } else if (c == '\b' && index > 0) {
            // Handle backspace: delete previous character
            index--;
            terminal_column--;
            terminal_putentryat(' ', terminal_color, terminal_column, terminal_row);
			update_cursor();
        } else if (index < 79 && uc >= 32 && uc != 127) {
            // Add printable character (including extended VGA chars) to buffer
            buffer[index++] = c;
            terminal_putchar(c);
        }
    }
}

/**
 * @brief Multiboot entry point
 * Called by GRUB bootloader to start kernel execution
 */
void _start() {
    kernel_main();
}
