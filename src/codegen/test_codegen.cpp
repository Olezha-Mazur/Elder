#include "../lexer/lexer.h"
#include "../parser/parser.h"
#include "codegen.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace elder;
std::string readFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Could not open file: " + path);
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

void printHexDump(const std::vector<uint8_t>& bytecode, std::ostream& out) {
    out << "\n=== HEX DUMP ===" << std::endl;
    const int bytesPerLine = 16;
    for (size_t i = 0; i < bytecode.size(); i += bytesPerLine) {
        out << std::hex << std::setw(4) << std::setfill('0') << i << ":  ";
        for (int j = 0; j < bytesPerLine; j++) {
            if (i + j < bytecode.size()) {
                out << std::hex << std::setw(2) << std::setfill('0')
                    << (int)bytecode[i + j] << " ";
            } else {
                out << "   ";
            }

            if (j == 7) {
                out << " ";
            }
        }

        out << " |";
        for (int j = 0; j < bytesPerLine && i + j < bytecode.size(); j++) {
            uint8_t byte = bytecode[i + j];
            if (byte >= 32 && byte <= 126) {
                out << (char)byte;
            } else {
                out << ".";
            }
        }

        out << "|";
        out << std::dec << std::endl;
    }

    out << std::endl;
}

void testCodegen(const std::string& source, const std::string& testName) {
    std::cout << "=== " << testName << " ===" << std::endl;
    try {
        Lexer lexer(source);
        std::vector<Token> tokens = lexer.tokenize();
        Parser parser(tokens);
        std::unique_ptr<Program> program = parser.parse();
        CodeGenerator codegen;
        codegen.generate(program.get());
        printHexDump(codegen.getBytecode(), std::cout);
        codegen.disassemble(std::cout);
        std::cout << "\n✓ OK - Байткод сгенерирован успешно" << std::endl;
        std::cout << "Размер байткода: " << codegen.getBytecode().size()
                  << " байт" << std::endl;
        std::cout << "Функций: " << codegen.getFunctions().size() << std::endl;
        std::cout << std::endl;
    } catch (const std::exception& e) {
        std::cout << "✗ FAILED: " << e.what() << std::endl;
        std::cout << std::endl;
    }
}

void testSimpleFunction() {
    testCodegen("spell main() int {\n"
                "  cast 42\n"
                "}",
                "Тест 1: Простая функция");
}

void testArithmetic() {
    testCodegen("spell main() int {\n"
                "  cast 2 + 3 * 4\n"
                "}",
                "Тест 2: Арифметика");
}

void testVariable() {
    testCodegen("spell main() int {\n"
                "  smn x int = 10\n"
                "  smn y int = 20\n"
                "  cast x + y\n"
                "}",
                "Тест 3: Переменные");
}

void testIf() {
    testCodegen("spell main() int {\n"
                "  smn x int = 10\n"
                "  if (x > 5) {\n"
                "    cast 1\n"
                "  } else {\n"
                "    cast 0\n"
                "  }\n"
                "}",
                "Тест 4: If-Else");
}

void testWhile() {
    testCodegen("spell main() int {\n"
                "  smn i int = 0\n"
                "  smn sum int = 0\n"
                "  while (i < 5) {\n"
                "    sum = sum + i\n"
                "    i = i + 1\n"
                "  }\n"
                "  cast sum\n"
                "}",
                "Тест 5: While цикл");
}

void testFor() {
    testCodegen("spell main() int {\n"
                "  smn sum int = 0\n"
                "  for (i int: 1 => 5) {\n"
                "    sum = sum + i\n"
                "  }\n"
                "  cast sum\n"
                "}",
                "Тест 6: For цикл");
}

void testFunctionCall() {
    testCodegen("spell add(a int, b int) int {\n"
                "  cast a + b\n"
                "}\n"
                "spell main() int {\n"
                "  cast add(10, 20)\n"
                "}",
                "Тест 7: Вызов функции");
}

void testArray() {
    testCodegen("spell main() int {\n"
                "  smn arr int[3] = {10, 20, 30}\n"
                "  arr[1] = 25\n"
                "  cast arr[1]\n"
                "}",
                "Тест 8: Массивы");
}

void testPrint() {
    testCodegen("spell main() int {\n"
                "  print(42)\n"
                "  cast 0\n"
                "}",
                "Тест 9: Print");
}

void testFactorial() {
    testCodegen("spell factorial(n int) int {\n"
                "  if (n <= 1) {\n"
                "    cast 1\n"
                "  }\n"
                "  cast n * factorial(n - 1)\n"
                "}\n"
                "spell main() int {\n"
                "  cast factorial(5)\n"
                "}",
                "Тест 10: Факториал (рекурсия)");
}

int main(int argc, char* argv[]) {
    if (argc > 1) {
        try {
            std::string source = readFile(argv[1]);
            std::cout << "Компиляция файла: " << argv[1] << std::endl;
            std::cout << std::endl;
            Lexer lexer(source);
            std::vector<Token> tokens = lexer.tokenize();
            Parser parser(tokens);
            std::unique_ptr<Program> program = parser.parse();
            CodeGenerator codegen;
            codegen.generate(program.get());
            printHexDump(codegen.getBytecode(), std::cout);
            codegen.disassemble(std::cout);
            std::string outFile = std::string(argv[1]) + ".arcv";
            codegen.writeBytecodeFile(outFile);
            std::cout << "\n✓ Байткод записан в файл: " << outFile << std::endl;
            std::cout << "Размер: " << codegen.getBytecode().size() << " байт"
                      << std::endl;
        } catch (const std::exception& e) {
            std::cerr << "Ошибка: " << e.what() << std::endl;
            return 1;
        }

    } else {
        std::cout << "╔═══════════════════════════════════════════╗"
                  << std::endl;
        std::cout << "║   Тестирование генератора байткода Elder   ║"
                  << std::endl;
        std::cout << "╚═══════════════════════════════════════════╝"
                  << std::endl;
        std::cout << std::endl;
        testSimpleFunction();
        testArithmetic();
        testVariable();
        testIf();
        testWhile();
        testFor();
        testFunctionCall();
        testArray();
        testPrint();
        testFactorial();
        std::cout << "Все тесты завершены." << std::endl;
    }

    return 0;
}
