#include "vfs.h"
#include <ctype.h>

// Вспомогательная функция для парсинга пути
char** parse_path(const char* path, int* component_count) {
    char** components = NULL;
    int count = 0;
    
    // Подсчитываем количество компонентов
    const char* p = path;
    while (*p) {
        if (*p == '/' || *p == '\\') {
            count++;
        }
        p++;
    }
    
    // Добавляем один компонент для имени файла
    if (strlen(path) > 0 && *(path + strlen(path) - 1) != '/' && *(path + strlen(path) - 1) != '\\') {
        count++;
    }
    
    *component_count = count;
    
    if (count == 0) {
        return NULL;
    }
    
    components = malloc(count * sizeof(char*));
    if (!components) {
        return NULL;
    }
    
    // Парсим путь
    char* path_copy = malloc(strlen(path) + 1);
    if (!path_copy) {
        free(components);
        return NULL;
    }
    strcpy(path_copy, path);
    
    char* token = strtok(path_copy, "/\\");
    int i = 0;
    
    while (token != NULL && i < count) {
        components[i] = malloc(strlen(token) + 1);
        if (components[i]) {
            strcpy(components[i], token);
        }
        token = strtok(NULL, "/\\");
        i++;
    }
    
    free(path_copy);
    return components;
}

// Вспомогательная функция для освобождения компонентов пути
void free_path_components(char** components, int count) {
    if (components) {
        for (int i = 0; i < count; i++) {
            free(components[i]);
        }
        free(components);
    }
}

// Создание новой виртуальной файловой системы
VirtualFileSystem* vfs_create(const char* name) {
    VirtualFileSystem* vfs = malloc(sizeof(VirtualFileSystem));
    if (!vfs) {
        return NULL;
    }
    
    strcpy(vfs->filesystem_name, name ? name : "VFS");
    vfs->root = NULL;
    strcpy(vfs->current_path, "/");
    
    // Создаем корневую директорию
    VirtualFileNode* root_node = vfs_create_node(vfs, "/", FILE_TYPE_DIRECTORY, 0);
    if (!root_node) {
        free(vfs);
        return NULL;
    }
    
    vfs->root = root_node;
    return vfs;
}

// Уничтожение виртуальной файловой системы
void vfs_destroy(VirtualFileSystem* vfs) {
    if (vfs) {
        if (vfs->root) {
            vfs_free_node(vfs->root);
        }
        free(vfs);
    }
}

// Создание узла в файловой системе
VirtualFileNode* vfs_create_node(VirtualFileSystem* vfs, const char* name, FileType type, size_t size) {
    VirtualFileNode* node = malloc(sizeof(VirtualFileNode));
    if (!node) {
        return NULL;
    }
    
    memset(node, 0, sizeof(VirtualFileNode));
    
    strncpy(node->file.name, name, sizeof(node->file.name) - 1);
    node->file.name[sizeof(node->file.name) - 1] = '\0';
    node->file.type = type;
    node->file.size = size;
    node->file.created_time = time(NULL);
    node->file.modified_time = time(NULL);
    node->file.is_hidden = false;
    
    // Устанавливаем права доступа по умолчанию
    if (type == FILE_TYPE_DIRECTORY) {
        strcpy(node->file.permissions, "rwxr-xr-x");
    } else {
        strcpy(node->file.permissions, "rw-r--r--");
    }
    
    node->next = NULL;
    node->children = NULL;
    
    return node;
}

// Рекурсивное освобождение узла и его потомков
void vfs_free_node(VirtualFileNode* node) {
    if (node) {
        VirtualFileNode* child = node->children;
        while (child) {
            VirtualFileNode* next_child = child->next;
            vfs_free_node(child);
            child = next_child;
        }
        
        VirtualFileNode* sibling = node->next;
        free(node);
        node = sibling;
    }
}

// Поиск узла по пути
VirtualFileNode* vfs_find_node(VirtualFileSystem* vfs, const char* path) {
    if (!vfs || !path) {
        return NULL;
    }
    
    // Если путь начинается с '/', то это абсолютный путь
    bool absolute = (path[0] == '/' || path[0] == '\\');
    
    // Получаем путь к текущему каталогу
    char current_dir[1024];
    if (absolute) {
        strcpy(current_dir, path);
    } else {
        strcpy(current_dir, vfs->current_path);
        if (strcmp(current_dir, "/") != 0) {
            strcat(current_dir, "/");
        }
        strcat(current_dir, path);
    }
    
    // Парсим путь
    int component_count;
    char** components = parse_path(current_dir, &component_count);
    if (!components) {
        return NULL;
    }
    
    VirtualFileNode* current = vfs->root;
    
    // Начинаем с корня
    if (component_count == 0) {
        free_path_components(components, component_count);
        return current;
    }
    
    // Если путь начинается с корня "/"
    if (component_count == 1 && strcmp(components[0], "") == 0) {
        free_path_components(components, component_count);
        return vfs->root;
    }
    
    // Переходим по компонентам пути
    for (int i = 0; i < component_count; i++) {
        if (strcmp(components[i], ".") == 0) {
            // Текущий каталог, игнорируем
            continue;
        } else if (strcmp(components[i], "..") == 0) {
            // Родительский каталог, возвращаемся назад
            // В данной реализации просто пропускаем
            continue;
        } else {
            // Ищем дочерний элемент с таким именем
            VirtualFileNode* found = NULL;
            VirtualFileNode* child = current->children;
            
            while (child) {
                if (strcmp(child->file.name, components[i]) == 0) {
                    found = child;
                    break;
                }
                child = child->next;
            }
            
            if (!found) {
                free_path_components(components, component_count);
                return NULL;
            }
            
            current = found;
        }
    }
    
    free_path_components(components, component_count);
    return current;
}

// Создание файла
int vfs_create_file(VirtualFileSystem* vfs, const char* path, size_t size) {
    if (!vfs || !path) {
        return -1;
    }
    
    // Проверяем, существует ли уже такой файл или директория
    VirtualFileNode* existing = vfs_find_node(vfs, path);
    if (existing) {
        return -1; // Файл уже существует
    }
    
    // Разбираем путь на компоненты
    int component_count;
    char** components = parse_path(path, &component_count);
    if (!components) {
        return -1;
    }
    
    // Находим родительскую директорию
    VirtualFileNode* parent = NULL;
    if (component_count > 1) {
        char parent_path[1024] = "";
        for (int i = 0; i < component_count - 1; i++) {
            if (i > 0) strcat(parent_path, "/");
            strcat(parent_path, components[i]);
        }
        parent = vfs_find_node(vfs, parent_path);
    } else {
        parent = vfs->root; // Корневая директория
    }
    
    if (!parent) {
        free_path_components(components, component_count);
        return -1;
    }
    
    // Создаем новый файл
    VirtualFileNode* file_node = vfs_create_node(vfs, components[component_count - 1], FILE_TYPE_REGULAR, size);
    if (!file_node) {
        free_path_components(components, component_count);
        return -1;
    }
    
    // Добавляем файл в список детей родителя
    file_node->next = parent->children;
    parent->children = file_node;
    
    free_path_components(components, component_count);
    return 0;
}

// Создание директории
int vfs_create_directory(VirtualFileSystem* vfs, const char* path) {
    if (!vfs || !path) {
        return -1;
    }
    
    // Проверяем, существует ли уже такой файл или директория
    VirtualFileNode* existing = vfs_find_node(vfs, path);
    if (existing) {
        return -1; // Уже существует
    }
    
    // Разбираем путь на компоненты
    int component_count;
    char** components = parse_path(path, &component_count);
    if (!components) {
        return -1;
    }
    
    // Находим родительскую директорию
    VirtualFileNode* parent = NULL;
    if (component_count > 1) {
        char parent_path[1024] = "";
        for (int i = 0; i < component_count - 1; i++) {
            if (i > 0) strcat(parent_path, "/");
            strcat(parent_path, components[i]);
        }
        parent = vfs_find_node(vfs, parent_path);
    } else {
        parent = vfs->root; // Корневая директория
    }
    
    if (!parent) {
        free_path_components(components, component_count);
        return -1;
    }
    
    // Создаем новую директорию
    VirtualFileNode* dir_node = vfs_create_node(vfs, components[component_count - 1], FILE_TYPE_DIRECTORY, 0);
    if (!dir_node) {
        free_path_components(components, component_count);
        return -1;
    }
    
    // Добавляем директорию в список детей родителя
    dir_node->next = parent->children;
    parent->children = dir_node;
    
    free_path_components(components, component_count);
    return 0;
}

// Удаление файла
int vfs_delete_file(VirtualFileSystem* vfs, const char* path) {
    if (!vfs || !path) {
        return -1;
    }
    
    VirtualFileNode* node = vfs_find_node(vfs, path);
    if (!node || node->file.type != FILE_TYPE_REGULAR) {
        return -1; // Не файл или не найден
    }
    
    // Для простоты реализации просто освобождаем память
    vfs_free_node(node);
    return 0;
}

// Удаление директории
int vfs_delete_directory(VirtualFileSystem* vfs, const char* path) {
    if (!vfs || !path) {
        return -1;
    }
    
    VirtualFileNode* node = vfs_find_node(vfs, path);
    if (!node || node->file.type != FILE_TYPE_DIRECTORY) {
        return -1; // Не директория или не найдена
    }
    
    // Удаляем директорию и все её содержимое
    vfs_free_node(node);
    return 0;
}

// Переименование
int vfs_rename(VirtualFileSystem* vfs, const char* old_path, const char* new_path) {
    if (!vfs || !old_path || !new_path) {
        return -1;
    }
    
    VirtualFileNode* node = vfs_find_node(vfs, old_path);
    if (!node) {
        return -1;
    }
    
    // Устанавливаем новое имя
    strncpy(node->file.name, new_path, sizeof(node->file.name) - 1);
    node->file.name[sizeof(node->file.name) - 1] = '\0';
    
    return 0;
}

// Копирование
int vfs_copy(VirtualFileSystem* vfs, const char* src_path, const char* dst_path) {
    if (!vfs || !src_path || !dst_path) {
        return -1;
    }
    
    VirtualFileNode* src_node = vfs_find_node(vfs, src_path);
    if (!src_node) {
        return -1;
    }
    
    // Создаем новый узел с тем же содержимым
    VirtualFileNode* dst_node = vfs_create_node(vfs, src_node->file.name, src_node->file.type, src_node->file.size);
    if (!dst_node) {
        return -1;
    }
    
    // Копируем данные
    memcpy(&dst_node->file, &src_node->file, sizeof(VirtualFile));
    
    // Добавляем в нужное место
    // Для упрощения, добавляем в корень
    dst_node->next = vfs->root->children;
    vfs->root->children = dst_node;
    
    return 0;
}

// Запись в файл
int vfs_write_file(VirtualFileSystem* vfs, const char* path, const void* data, size_t size) {
    if (!vfs || !path || !data) {
        return -1;
    }
    
    VirtualFileNode* node = vfs_find_node(vfs, path);
    if (!node || node->file.type != FILE_TYPE_REGULAR) {
        return -1;
    }
    
    // Обновляем размер и время модификации
    node->file.size = size;
    node->file.modified_time = time(NULL);
    
    return 0;
}

// Чтение из файла
int vfs_read_file(VirtualFileSystem* vfs, const char* path, void* buffer, size_t size) {
    if (!vfs || !path || !buffer) {
        return -1;
    }
    
    VirtualFileNode* node = vfs_find_node(vfs, path);
    if (!node || node->file.type != FILE_TYPE_REGULAR) {
        return -1;
    }
    
    // Проверяем, достаточно ли места в буфере
    if (size < node->file.size) {
        return -1;
    }
    
    // В реальной реализации здесь должна быть логика чтения данных
    // Для упрощения просто возвращаем 0 (успешно)
    return 0;
}

// Смена директории
int vfs_change_directory(VirtualFileSystem* vfs, const char* path) {
    if (!vfs || !path) {
        return -1;
    }
    
    VirtualFileNode* node = vfs_find_node(vfs, path);
    if (!node || node->file.type != FILE_TYPE_DIRECTORY) {
        return -1;
    }
    
    // Обновляем текущий путь
    strcpy(vfs->current_path, path);
    return 0;
}

// Получение текущего пути
char* vfs_get_current_path(VirtualFileSystem* vfs) {
    if (!vfs) {
        return NULL;
    }
    
    return vfs->current_path;
}

// Получение информации о файле
char* vfs_get_file_info(VirtualFileSystem* vfs, const char* path) {
    if (!vfs || !path) {
        return NULL;
    }
    
    VirtualFileNode* node = vfs_find_node(vfs, path);
    if (!node) {
        return NULL;
    }
    
    static char info[1024];
    snprintf(info, sizeof(info),
             "Name: %s\nType: %s\nSize: %zu bytes\nCreated: %ld\nModified: %ld\nPermissions: %s\nHidden: %s\n",
             node->file.name,
             node->file.type == FILE_TYPE_REGULAR ? "Regular File" :
             node->file.type == FILE_TYPE_DIRECTORY ? "Directory" : "Symlink",
             node->file.size,
             node->file.created_time,
             node->file.modified_time,
             node->file.permissions,
             node->file.is_hidden ? "Yes" : "No");
    
    return info;
}

// Вывод дерева файловой системы
void vfs_print_tree(VirtualFileSystem* vfs, int depth) {
    if (!vfs || !vfs->root) {
        return;
    }
    
    // Выводим корневой узел
    printf("%*s%s (%s)\n", depth * 2, "", vfs->root->file.name,
           vfs->root->file.type == FILE_TYPE_REGULAR ? "file" :
           vfs->root->file.type == FILE_TYPE_DIRECTORY ? "directory" : "symlink");
    
    // Рекурсивно выводим дочерние элементы
    VirtualFileNode* child = vfs->root->children;
    while (child) {
        if (child->file.type == FILE_TYPE_DIRECTORY) {
            printf("%*s%s/\n", depth * 2, "", child->file.name);
        } else {
            printf("%*s%s\n", depth * 2, "", child->file.name);
        }
        child = child->next;
    }
}