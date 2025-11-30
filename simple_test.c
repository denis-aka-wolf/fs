#include "vfs.h"
#include <stdio.h>
#include <stdlib.h>

int main() {
    // Создаем виртуальную файловую систему
    VirtualFileSystem* vfs = vfs_create("MyVirtualFS");
    if (!vfs) {
        fprintf(stderr, "Ошибка создания виртуальной файловой системы\n");
        return 1;
    }
    
    printf("Создана виртуальная файловая система: %s\n", vfs->filesystem_name);
    
    // Создаем директорию
    printf("Создаем директорию...\n");
    if (vfs_create_directory(vfs, "/home") == 0) {
        printf("Создана директория /home\n");
    }
    
    // Показываем информацию о файле
    printf("Получаем информацию о файле...\n");
    char* info = vfs_get_file_info(vfs, "/home");
    if (info) {
        printf("%s\n", info);
    }
    
    // Выводим дерево файловой системы
    printf("Дерево файловой системы:\n");
    vfs_print_tree(vfs, 0);
    
    // Очищаем ресурсы
    vfs_destroy(vfs);
    printf("Виртуальная файловая система уничтожена\n");
    
    return 0;
}