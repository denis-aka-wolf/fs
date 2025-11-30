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
    
    // Создаем директории
    printf("\nСоздаем директории...\n");
    if (vfs_create_directory(vfs, "/home") == 0) {
        printf("Создана директория /home\n");
    } else {
        printf("Не удалось создать директорию /home\n");
    }
    
    if (vfs_create_directory(vfs, "/home/user") == 0) {
        printf("Создана директория /home/user\n");
    } else {
        printf("Не удалось создать директорию /home/user\n");
    }
    
    // Создаем файлы
    printf("\nСоздаем файлы...\n");
    if (vfs_create_file(vfs, "/home/user/document.txt", 1024) == 0) {
        printf("Создан файл /home/user/document.txt\n");
    } else {
        printf("Не удалось создать файл /home/user/document.txt\n");
    }
    
    // Показываем информацию о файлах
    printf("\nИнформация о файлах:\n");
    char* info;
    info = vfs_get_file_info(vfs, "/home/user/document.txt");
    if (info) {
        printf("%s\n", info);
    } else {
        printf("Не удалось получить информацию о файле /home/user/document.txt\n");
    }
    
    // Показываем информацию о директории
    info = vfs_get_file_info(vfs, "/home/user");
    if (info) {
        printf("Информация о директории /home/user:\n%s\n", info);
    } else {
        printf("Не удалось получить информацию о директории /home/user\n");
    }
    
    // Выводим дерево файловой системы
    printf("\nДерево файловой системы:\n");
    vfs_print_tree(vfs, 0);
    
    // Очищаем ресурсы
    vfs_destroy(vfs);
    printf("\nВиртуальная файловая система уничтожена\n");
    
    return 0;
}