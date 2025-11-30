# Makefile для проекта виртуальной файловой системы

CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -pedantic
LIBS =

# Цели сборки
TARGET_LIB = libvfs.a
TARGET_EXAMPLE = example_runner
TARGET_SIMPLE = simple_test_runner
SOURCES = vfs.c
HEADERS = vfs.h
EXAMPLE_SOURCE = example.c
SIMPLE_SOURCE = simple_test.c

# Основная цель
all: $(TARGET_LIB) $(TARGET_EXAMPLE) $(TARGET_SIMPLE)

# Сборка статической библиотеки
$(TARGET_LIB): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) -c $(SOURCES) -o vfs.o
	ar rcs $(TARGET_LIB) vfs.o

# Сборка примера использования
$(TARGET_EXAMPLE): $(TARGET_LIB) $(EXAMPLE_SOURCE)
	$(CC) $(CFLAGS) -o $(TARGET_EXAMPLE) $(EXAMPLE_SOURCE) -L. -lvfs

# Сборка простого теста
$(TARGET_SIMPLE): $(TARGET_LIB) $(SIMPLE_SOURCE)
	$(CC) $(CFLAGS) -o $(TARGET_SIMPLE) $(SIMPLE_SOURCE) -L. -lvfs

# Очистка
clean:
	rm -f *.o $(TARGET_LIB) $(TARGET_EXAMPLE)

# Пересборка
rebuild: clean all

# Проверка синтаксиса
check-syntax:
	$(CC) -fsyntax-only $(SOURCES) $(HEADERS)

# Проверка стиля кода
check-style:
	clang-format -style=google $(SOURCES) $(HEADERS) | diff -u $(SOURCES) $(HEADERS) || true

.PHONY: all clean rebuild check-syntax check-style