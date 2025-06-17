#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <stdint.h>
#include <stdbool.h>

#define MAX_FILENAME_LENGTH 64
#define MAX_FILES 256
#define MAX_FILE_SIZE 4096
#define MAX_PATH_LENGTH 256

// Permessi dei file
#define FS_PERM_READ  0x04
#define FS_PERM_WRITE 0x02
#define FS_PERM_EXEC  0x01

typedef struct {
    char name[MAX_FILENAME_LENGTH];
    uint8_t* data;
    uint32_t size;
    uint32_t allocated_size;
    uint8_t permissions;
    bool is_directory;
} file_t;

typedef struct fs_node {
    file_t file;
    struct fs_node* parent;
    struct fs_node* children;
    struct fs_node* next_sibling;
} fs_node_t;

// Inizializzazione filesystem
void fs_init(void);

// Operazioni base su file
fs_node_t* fs_create_file(const char* path, bool is_directory);
bool fs_delete_file(const char* path);
fs_node_t* fs_open(const char* path);
bool fs_write_file(const char* path, const uint8_t* data, size_t size);
bool fs_read_file(const char* path, uint8_t* buffer, size_t* size);
size_t fs_get_file_size(const char* path);
fs_node_t* fs_get_root(void);

// Operazioni su directory
bool fs_list_directory(const char* path);
bool fs_change_directory(const char* path);
const char* fs_get_current_path(void);

// Utilità
bool fs_path_exists(const char* path);
void fs_normalize_path(char* path);

#endif // FILESYSTEM_H