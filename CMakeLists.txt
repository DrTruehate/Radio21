cmake_minimum_required(VERSION 3.20)
project(Radio21 C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Генерируем файл для работы автодополнения clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK4 REQUIRED IMPORTED_TARGET gtk4)

# Собираем все .c файлы из папки src
file(GLOB_RECURSE SOURCES "src/*.c")

add_executable(${PROJECT_NAME} ${SOURCES})

# Указываем путь к заголовочным файлам (.h)
target_include_directories(${PROJECT_NAME} PRIVATE include)
# Подключаем внешние библиотеки
target_link_libraries(${PROJECT_NAME} PRIVATE PkgConfig::GTK4 m)

# Копируем интерфейс и стили в папку сборки
configure_file(window.ui window.ui COPYONLY)
configure_file(styles.css styles.css COPYONLY)
