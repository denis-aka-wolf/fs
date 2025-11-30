#ifndef VFS_H
#define VFS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

// Типы данных для представления файлов и директорий
typedef enum {
    FILE_TYPE_REGULAR,
    FILE_TYPE_DIRECTORY,
    FILE_TYPE_SYMLINK
} FileType;

typedef struct {
    char name[256];
    FileType type;
    size_t size;
    time_t created_time;
    time_t modified_time;
    char permissions[10]; // Например: "rwxr-xr-x"
    bool is_hidden;
} VirtualFile;

typedef struct VirtualFileNode {
    VirtualFile file;
    struct VirtualFileNode* next;
    struct VirtualFileNode* children; // Для директорий
} VirtualFileNode;

// Основная структура виртуальной файловой системы
typedef struct {
    VirtualFileNode* root;
    char current_path[1024];
    char filesystem_name[256];
} VirtualFileSystem;

// Функции для работы с виртуальной файловой системой
VirtualFileSystem* vfs_create(const char* name);
void vfs_destroy(VirtualFileSystem* vfs);

// Функции управления файлами и директориями
int vfs_create_file(VirtualFileSystem* vfs, const char* path, size_t size);
int vfs_create_directory(VirtualFileSystem* vfs, const char* path);
int vfs_delete_file(VirtualFileSystem* vfs, const char* path);
int vfs_delete_directory(VirtualFileSystem* vfs, const char* path);
int vfs_rename(VirtualFileSystem* vfs, const char* old_path, const char* new_path);
int vfs_copy(VirtualFileSystem* vfs, const char* src_path, const char* dst_path);

// Функции для работы с содержимым файлов
int vfs_write_file(VirtualFileSystem* vfs, const char* path, const void* data, size_t size);
int vfs_read_file(VirtualFileSystem* vfs, const char* path, void* buffer, size_t size);

// Функции для навигации по файловой системе
int vfs_change_directory(VirtualFileSystem* vfs, const char* path);
char* vfs_get_current_path(VirtualFileSystem* vfs);
char* vfs_get_file_info(VirtualFileSystem* vfs, const char* path);

// Вспомогательные функции
VirtualFileNode* vfs_find_node(VirtualFileSystem* vfs, const char* path);
VirtualFileNode* vfs_create_node(VirtualFileSystem* vfs, const char* name, FileType type, size_t size);
void vfs_free_node(VirtualFileNode* node);
void vfs_print_tree(VirtualFileSystem* vfs, int depth);

#endif // VFS_H