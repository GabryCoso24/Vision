/**
 * @file filesystem.c
 * @brief Virtual Filesystem Implementation
 * 
 * In-memory tree-based filesystem with support for directories and files.
 * Provides tree navigation, file I/O, and basic filesystem operations.
 */

#include <stddef.h>
#include "include/filesystem.h"
#include "include/terminal.h"
#include "include/string.h"
#include "include/kmalloc.h"

/**< Root directory node */
static fs_node_t* root_node = NULL;
/**< Current working directory */
static fs_node_t* current_directory = NULL;
/**< Current path string */
static char current_path[MAX_PATH_LENGTH] __attribute__((unused)) = "/";

/**
 * @brief Resolve user path to canonical absolute path
 * Handles relative paths, '.', '..', and repeated '/'.
 */
static void fs_resolve_path(const char* input_path, char* resolved) {
    char full_path[MAX_PATH_LENGTH];
    char temp[MAX_PATH_LENGTH];
    char components[32][MAX_FILENAME_LENGTH];
    int component_count = 0;

    if (!input_path || !*input_path) {
        strcpy(resolved, fs_get_current_path());
        return;
    }

    if (input_path[0] == '/') {
        strcpy(full_path, input_path);
    } else {
        strcpy(full_path, fs_get_current_path());
        if (strcmp(full_path, "/") != 0) {
            strcat(full_path, "/");
        }
        strcat(full_path, input_path);
    }

    strcpy(temp, full_path);
    char* token = strtok(temp, "/");
    while (token) {
        if (strcmp(token, ".") == 0 || strcmp(token, "") == 0) {
            // Skip current directory marker
        } else if (strcmp(token, "..") == 0) {
            if (component_count > 0) {
                component_count--;
            }
        } else if (component_count < 32) {
            strncpy(components[component_count], token, MAX_FILENAME_LENGTH - 1);
            components[component_count][MAX_FILENAME_LENGTH - 1] = '\0';
            component_count++;
        }
        token = strtok(NULL, "/");
    }

    if (component_count == 0) {
        strcpy(resolved, "/");
        return;
    }

    resolved[0] = '\0';
    for (int i = 0; i < component_count; i++) {
        strcat(resolved, "/");
        strcat(resolved, components[i]);
    }
}

/**
 * @brief Create a new filesystem node
 * Allocates and initializes a file or directory node
 * 
 * @param name Node name
 * @param is_directory true for directory, false for file
 * @return Pointer to new node or NULL if allocation failed
 */
static fs_node_t* create_node(const char* name, bool is_directory) {
    fs_node_t* node = (fs_node_t*)kmalloc(sizeof(fs_node_t));
    if (!node) return NULL;
    
    strcpy(node->file.name, name);
    node->file.is_directory = is_directory;
    node->file.size = 0;
    node->file.permissions = FS_PERM_READ | FS_PERM_WRITE;
    
    if (!is_directory) {
        // Lazy allocation: allocate file buffer on first write
        node->file.data = NULL;
        node->file.allocated_size = 0;
    } else {
        node->file.data = NULL;
        node->file.allocated_size = 0;
    }
    
    node->parent = NULL;
    node->children = NULL;
    node->next_sibling = NULL;
    
    return node;
}

/**
 * @brief Initialize filesystem with root directory
 * Creates standard system directories (/bin, /etc, /home, /tmp)
 */
void fs_init(void) {
    root_node = create_node("/", true);
    current_directory = root_node;
    
    // Create standard system directories
    fs_create_file("/bin", true);
    fs_create_file("/etc", true);
    fs_create_file("/home", true);
    fs_create_file("/tmp", true);
}

/**
 * @brief Create a file or directory
 * 
 * @param path File/directory path
 * @param is_directory true to create directory
 * @return Pointer to created node or NULL if failed
 */
fs_node_t* fs_create_file(const char* path, bool is_directory) {
    char normalized_path[MAX_PATH_LENGTH];
    fs_resolve_path(path, normalized_path);
    
    // Check if already exists
    if (fs_path_exists(normalized_path)) {
        return NULL;
    }
    
    // Find parent path
    char parent_path[MAX_PATH_LENGTH];
    char filename[MAX_FILENAME_LENGTH];
    
    if (strcmp(normalized_path, "/") == 0) {
        return NULL;
    }

    // Extract filename from absolute path using the last '/'
    int last_slash_index = -1;
    for (int i = 0; normalized_path[i] != '\0'; i++) {
        if (normalized_path[i] == '/') {
            last_slash_index = i;
        }
    }

    if (last_slash_index < 0 || normalized_path[last_slash_index + 1] == '\0') {
        return NULL;
    }

    strcpy(filename, &normalized_path[last_slash_index + 1]);
    if (last_slash_index == 0) {
        strcpy(parent_path, "/");
    } else {
        strncpy(parent_path, normalized_path, (size_t)last_slash_index);
        parent_path[last_slash_index] = '\0';
    }
    
    // Find parent node
    fs_node_t* parent = fs_open(parent_path);
    if (!parent || !parent->file.is_directory) {
        return NULL;
    }
    
    // Create new node
    fs_node_t* new_node = create_node(filename, is_directory);
    if (!new_node) return NULL;
    
    // Link new node to parent
    new_node->parent = parent;
    if (!parent->children) {
        parent->children = new_node;
    } else {
        fs_node_t* sibling = parent->children;
        while (sibling->next_sibling) {
            sibling = sibling->next_sibling;
        }
        sibling->next_sibling = new_node;
    }
    
    return new_node;
}

/**
 * @brief List directory contents
 * Displays files and directories in ls-like format
 * 
 * @param path Directory path (NULL for current directory)
 * @return true if successful
 */
bool fs_list_directory(const char* path) {
    fs_node_t* dir = path ? fs_open(path) : current_directory;
    if (!dir || !dir->file.is_directory) {
        return false;
    }
    
    fs_node_t* child = dir->children;
    while (child) {
        print(child->file.is_directory ? "d" : "-");
        print(child->file.permissions & FS_PERM_READ ? "r" : "-");
        print(child->file.permissions & FS_PERM_WRITE ? "w" : "-");
        print(child->file.permissions & FS_PERM_EXEC ? "x" : "-");
        print(" ");
        
        if (child->file.is_directory) {
            print("/");
        }
        print(child->file.name);
        print("\n");
        
        child = child->next_sibling;
    }
    
    return true;
}

void fs_normalize_path(char* path) {
    // Remove double slashes and handle . and ..
    char* read = path;
    char* write = path;
    char* last_slash = NULL;
    
    while (*read) {
        if (*read == '/') {
            if (write == path || *(write-1) != '/') {
                last_slash = write;
                *write++ = *read;
            }
        } else if (*read == '.') {
            if (*(read+1) == '/' || *(read+1) == '\0') {
                read++; // Skip . and continue
                continue;
            } else if (*(read+1) == '.' && (*(read+2) == '/' || *(read+2) == '\0')) {
                if (last_slash && last_slash != path) {
                    write = last_slash;
                    while (last_slash > path && *(--last_slash) != '/');
                }
                read += 2;
                continue;
            }
            *write++ = *read;
        } else {
            *write++ = *read;
        }
        read++;
    }
    
    *write = '\0';
    if (write > path && *(write-1) == '/' && write-1 != path)
        *(write-1) = '\0';
}

bool fs_path_exists(const char* path) {
    return fs_open(path) != NULL;
}

fs_node_t* fs_open(const char* path) {
    if (!path || !*path) return NULL;

    char resolved_path[MAX_PATH_LENGTH];
    fs_resolve_path(path, resolved_path);
    
    // Handle root directory
    if (strcmp(resolved_path, "/") == 0) return root_node;
    
    // Start from root for absolute paths, or current directory for relative paths
    fs_node_t* current = root_node;
    
    char temp_path[MAX_PATH_LENGTH];
    if (resolved_path[0] == '/') {
        strncpy(temp_path, resolved_path + 1, MAX_PATH_LENGTH - 1);
        temp_path[MAX_PATH_LENGTH - 1] = '\0';
    } else {
        strncpy(temp_path, resolved_path, MAX_PATH_LENGTH - 1);
        temp_path[MAX_PATH_LENGTH - 1] = '\0';
    }
    
    char* token = strtok(temp_path, "/");
    while (token) {
        bool found = false;
        fs_node_t* child = current->children;
        
        while (child) {
            if (strcmp(child->file.name, token) == 0) {
                current = child;
                found = true;
                break;
            }
            child = child->next_sibling;
        }
        
        if (!found) return NULL;
        token = strtok(NULL, "/");
    }
    
    return current;
}

bool fs_change_directory(const char* path) {
    fs_node_t* node = fs_open(path);
    if (!node || !node->file.is_directory) return false;
    
    current_directory = node;
    return true;
}

const char* fs_get_current_path(void) {
    static char path[MAX_PATH_LENGTH];
    char temp[MAX_PATH_LENGTH];
    fs_node_t* current = current_directory;
    
    temp[0] = '\0';
    while (current != root_node) {
        char component[MAX_PATH_LENGTH];
        strcpy(component, "/");
        strcat(component, current->file.name);
        strcpy(temp + strlen(component), temp);
        strcpy(temp, component);
        current = current->parent;
    }
    
    if (temp[0] == '\0') strcpy(temp, "/");
    strcpy(path, temp);
    return path;
}

bool fs_write_file(const char* path, const uint8_t* data, size_t size) {
    fs_node_t* node = fs_open(path);
    if (!node || node->file.is_directory || size > MAX_FILE_SIZE) {
        return false;
    }

    if (size > 0) {
        if (!node->file.data || node->file.allocated_size < size) {
            if (node->file.data) {
                kfree(node->file.data);
                node->file.data = NULL;
                node->file.allocated_size = 0;
            }

            node->file.data = (uint8_t*)kmalloc(size);
            if (!node->file.data) {
                return false;
            }
            node->file.allocated_size = (uint32_t)size;
        }
        memcpy(node->file.data, data, size);
    }
    
    node->file.size = size;
    return true;
}

bool fs_read_file(const char* path, uint8_t* buffer, size_t* size) {
    fs_node_t* node = fs_open(path);
    if (!node || node->file.is_directory) {
        return false;
    }
    
    memcpy(buffer, node->file.data, node->file.size);
    *size = node->file.size;
    return true;
}

size_t fs_get_file_size(const char* path) {
    fs_node_t* node = fs_open(path);
    if (!node || node->file.is_directory) {
        return 0;
    }
    return node->file.size;
}

/**
 * @brief Delete a file or directory
 * Removes node from filesystem tree and frees memory
 * 
 * @param path File/directory path to delete
 * @return true if successful, false if not found or directory not empty
 */
bool fs_delete_file(const char* path) {
    fs_node_t* node = fs_open(path);
    if (!node || node == root_node) {
        return false;
    }
    
    // If directory, check if empty
    if (node->file.is_directory && node->children) {
        return false;
    }
    
    // Remove from parent's children list
    if (node->parent) {
        if (node->parent->children == node) {
            node->parent->children = node->next_sibling;
        } else {
            fs_node_t* sibling = node->parent->children;
            while (sibling && sibling->next_sibling != node) {
                sibling = sibling->next_sibling;
            }
            if (sibling) {
                sibling->next_sibling = node->next_sibling;
            }
        }
    }
    
    // Free file data if it's a file
    if (!node->file.is_directory && node->file.data) {
        kfree(node->file.data);
    }
    
    // Free node itself
    kfree(node);
    
    return true;
}

