#include "lexer.h"
#include <fstream>
#include <iostream>
#include <sstream>

using namespace elder;
std::string readFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Не удалось открыть файл: " + filename);
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

void testLexer(const std::string& source, const std::string& testName) {
    std::cout << "\n=== " << testName << " ===" << std::endl;
    std::cout << "Исходный код:" << std::endl;
    std::cout << source << std::endl;
    std::cout << "\nТокены:" << std::endl;
    try {
        Lexer lexer(source);
        std::vector<Token> tokens = lexer.tokenize();
        for (const auto& token : tokens) {
            std::cout << token << std::endl;
        }

        std::cout << "✓ Успешно!" << std::endl;
    } catch (const std::exception& e) {
        std::cout << "✗ Ошибка: " << e.what() << std::endl;
    }
}

int main(int argc, char* argv[]) {
    std::cout << "Тестирование лексера Elder" << std::endl;
    std::cout << "===========================" << std::endl;
    testLexer("spell smn cast if else while for int bool print",
              "Тест 1: Ключевые слова");
    testLexer("my_var count123 MaxValue snake_case", "Тест 2: Идентификаторы");
    testLexer("0 42 -17 1000", "Тест 3: Числа");
    testLexer("+ - * / % == != < > <= >= && || ! = => -> :",
              "Тест 4: Операторы");
    testLexer("spell add(a int, b int) int {\n"
              "    cast a + b\n"
              "}\n",
              "Тест 5: Простая программа");
    testLexer("spell test() int {\n"
              "    cast 42\n"
              "}\n",
              "Тест 6: Комментарии");
    testLexer("for (i int : 1 => 10) {\n"
              "    print(i)\n"
              "}\n",
              "Тест 7: Цикл for");
    testLexer("smn numbers int[5] = {1, 2, 3, 4, 5}\n", "Тест 8: Массивы");
    testLexer("_private", "Тест 9: Ошибка - идентификатор начинается с _");
    if (argc > 1) {
        try {
            std::string source = readFile(argv[1]);
            testLexer(source, "Тест из файла: " + std::string(argv[1]));
        } catch (const std::exception& e) {
            std::cout << "Ошибка при чтении файла: " << e.what() << std::endl;
        }
    }

    return 0;
}
