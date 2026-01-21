cmake_minimum_required(VERSION 3.10)
project(Elder VERSION 1.0)

# Установить стандарт C++
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Флаги компиляции
if(MSVC)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /W4")
else()
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")
endif()

# Добавить AsmJit
add_subdirectory(external/asmjit)

# Включить директории с заголовочными файлами
include_directories(
    ${PROJECT_SOURCE_DIR}/src/lexer
    ${PROJECT_SOURCE_DIR}/src/parser
    ${PROJECT_SOURCE_DIR}/src/codegen
    ${PROJECT_SOURCE_DIR}/src/vm
    ${PROJECT_SOURCE_DIR}/src/jit
)

# Библиотека лексера
add_library(lexer
    src/lexer/lexer.cpp
)

# Библиотека парсера
add_library(parser
    src/parser/parser.cpp
)

# Библиотека генератора байткода
add_library(codegen
    src/codegen/codegen.cpp
)

# Библиотека JIT
add_library(jit
    src/jit/jit.cpp
    src/jit/profiler.cpp
)
target_link_libraries(jit asmjit::asmjit)

# Библиотека виртуальной машины
add_library(vm
    src/vm/vm.cpp
    src/vm/stack.cpp
    src/vm/heap.cpp
    src/vm/bytecode_loader.cpp
)
target_link_libraries(vm jit asmjit::asmjit)

# Тестовая программа для лексера
add_executable(test_lexer
    src/lexer/test_lexer.cpp
)
target_link_libraries(test_lexer lexer)

# Тестовая программа для парсера
add_executable(test_parser
    src/parser/test_parser.cpp
)
target_link_libraries(test_parser parser lexer codegen)

# Тестовая программа для генератора байткода
add_executable(test_codegen
    src/codegen/test_codegen.cpp
)
target_link_libraries(test_codegen codegen parser lexer)

# Тестовая программа для виртуальной машины
add_executable(test_vm
    src/vm/test_vm.cpp
)
target_link_libraries(test_vm vm codegen parser lexer)

# Программа для запуска VM с байт-кодом
add_executable(run_vm
    src/vm/run_vm.cpp
)
target_link_libraries(run_vm vm codegen parser lexer)

# Главная программа компилятора (будущая)
# add_executable(elder
#     src/main.cpp
# )
# target_link_libraries(elder vm codegen parser lexer)

# Опционально: установка
install(TARGETS test_lexer test_parser test_codegen test_vm run_vm DESTINATION bin)