cmake_minimum_required(VERSION 3.20)
project(radio21 C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Генерируем файл для работы автодополнения clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Собираем все .c файлы из папки src
file(GLOB_RECURSE SOURCES "src/*.c")

add_executable(${PROJECT_NAME} ${SOURCES})

# Указываем путь к заголовочным файлам (.h)
target_include_directories(${PROJECT_NAME} PRIVATE include)
