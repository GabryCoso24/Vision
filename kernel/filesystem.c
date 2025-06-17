#include <stddef.h>
#include "include/filesystem.h"
#include "include/terminal.h"
#include "include/string.h"
#include "include/kmalloc.h"


static fs_node_t* root_node = NULL;
static fs_node_t* current_directory = NULL;
static char current_path[MAX_PATH_LENGTH] __attribute__((unused)) = "/";


// Alloca un nuovo nodo
static fs_node_t* create_node(const char* name, bool is_directory) {
    fs_node_t* node = (fs_node_t*)kmalloc(sizeof(fs_node_t));
    if (!node) return NULL;
    
    strcpy(node->file.name, name);
    node->file.is_directory = is_directory;
    node->file.size = 0;
    node->file.permissions = FS_PERM_READ | FS_PERM_WRITE;
    
    if (!is_directory) {
        node->file.data = (uint8_t*)kmalloc(MAX_FILE_SIZE);
        node->file.allocated_size = MAX_FILE_SIZE;
    } else {
        node->file.data = NULL;
        node->file.allocated_size = 0;
    }
    
    node->parent = NULL;
    node->children = NULL;
    node->next_sibling = NULL;
    
    return node;
}

void fs_init(void) {
    root_node = create_node("/", true);
    current_directory = root_node;
    
    // Crea directory di sistema base
    fs_create_file("/bin", true);
    fs_create_file("/etc", true);
    fs_create_file("/home", true);
    fs_create_file("/tmp", true);
}

fs_node_t* fs_create_file(const char* path, bool is_directory) {
    char normalized_path[MAX_PATH_LENGTH];
    strcpy(normalized_path, path);
    fs_normalize_path(normalized_path);
    
    // Verifica se il file esiste già
    if (fs_path_exists(normalized_path)) {
        return NULL;
    }
    
    // Trova il percorso padre
    char parent_path[MAX_PATH_LENGTH];
    char filename[MAX_FILENAME_LENGTH];
    
    // Estrai il nome del file dal percorso
    const char* last_slash = strchr(normalized_path, '/');
    if (!last_slash) {
        strcpy(filename, normalized_path);
        strcpy(parent_path, fs_get_current_path());
    } else {
        strcpy(filename, last_slash + 1);
        strncpy(parent_path, normalized_path, last_slash - normalized_path);
        parent_path[last_slash - normalized_path] = '\0';
    }
    
    // Trova il nodo padre
    fs_node_t* parent = fs_open(parent_path);
    if (!parent || !parent->file.is_directory) {
        return NULL;
    }
    
    // Crea il nuovo nodo
    fs_node_t* new_node = create_node(filename, is_directory);
    if (!new_node) return NULL;
    
    // Collega il nuovo nodo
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
    
    // Handle root directory
    if (strcmp(path, "/") == 0) return root_node;
    
    // Start from root for absolute paths, or current directory for relative paths
    fs_node_t* current = *path == '/' ? root_node : current_directory;
    
    char temp_path[MAX_PATH_LENGTH];
    strcpy(temp_path, path);
    if (*path == '/') temp_path[0] = '\0';
    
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
    
    memcpy(node->file.data, data, size);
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

