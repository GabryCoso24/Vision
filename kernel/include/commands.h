#ifndef COMMANDS_H
#define COMMANDS_H

/**
 * @file commands.h
 * @brief Command execution system for Vision OS
 * 
 * This module provides the command interpreter and CLI functionality
 * for the Vision OS kernel. It handles parsing and executing user commands
 * including system commands, file operations, and utilities.
 */

// System version string
extern const char* VISION_VERSION;

/**
 * @brief Display available keyboard layouts
 */
void print_available_layouts(void);

/**
 * @brief Parse and execute a command string
 * @param command The command line to execute
 */
void execute_command(const char* command);

#endif // COMMANDS_H
