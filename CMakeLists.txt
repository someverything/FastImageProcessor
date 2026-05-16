cmake_minimum_required(VERSION 3.10)

# Название нашего проекта
project(FastImageProcessor)

# Заставляем CMake сгенерировать пути для clangd!
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Требуем современный стандарт C++
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ВАЖНО ДЛЯ HPC: Включаем максимальную оптимизацию (-O3 или /O2 в MSVC)
# Без этого код будет работать в разы медленнее
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose the type of build." FORCE)
endif()

# Говорим собрать исполняемый файл из нашего main.cpp
add_executable(FastImageProcessor main.cpp)