#include "../codegen/codegen.h"
#include "../lexer/lexer.h"
#include "parser.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace elder;
std::string binaryOpToString(BinaryOpType op) {
    switch (op) {
    case BinaryOpType::ADD:
        return "ADD";
    case BinaryOpType::SUB:
        return "SUB";
    case BinaryOpType::MUL:
        return "MUL";
    case BinaryOpType::DIV:
        return "DIV";
    case BinaryOpType::MOD:
        return "MOD";
    case BinaryOpType::EQ:
        return "EQ";
    case BinaryOpType::NE:
        return "NE";
    case BinaryOpType::LT:
        return "LT";
    case BinaryOpType::GT:
        return "GT";
    case BinaryOpType::LE:
        return "LE";
    case BinaryOpType::GE:
        return "GE";
    case BinaryOpType::AND:
        return "AND";
    case BinaryOpType::OR:
        return "OR";
    default:
        return "UNKNOWN";
    }
}

std::string unaryOpToString(UnaryOpType op) {
    switch (op) {
    case UnaryOpType::NEG:
        return "NEG";
    case UnaryOpType::NOT:
        return "NOT";
    default:
        return "UNKNOWN";
    }
}

void printExpression(const Expression* expr, int indent);
void printStatement(const Statement* stmt, int indent);
void printIndent(int indent) {
    for (int i = 0; i < indent; i++) {
        std::cout << "  ";
    }
}

void printExpression(const Expression* expr, int indent) {
    if (auto* intLit = dynamic_cast<const IntLiteral*>(expr)) {
        printIndent(indent);
        std::cout << "IntLiteral: " << intLit->value << std::endl;
    } else if (auto* var = dynamic_cast<const Variable*>(expr)) {
        printIndent(indent);
        std::cout << "Variable: " << var->name << std::endl;
    } else if (auto* binOp = dynamic_cast<const BinaryOp*>(expr)) {
        printIndent(indent);
        std::cout << "BinaryOp: " << binaryOpToString(binOp->op) << std::endl;
        printExpression(binOp->left.get(), indent + 1);
        printExpression(binOp->right.get(), indent + 1);
    } else if (auto* unOp = dynamic_cast<const UnaryOp*>(expr)) {
        printIndent(indent);
        std::cout << "UnaryOp: " << unaryOpToString(unOp->op) << std::endl;
        printExpression(unOp->operand.get(), indent + 1);
    } else if (auto* funcCall = dynamic_cast<const FunctionCall*>(expr)) {
        printIndent(indent);
        std::cout << "FunctionCall: " << funcCall->name << std::endl;
        for (const auto& arg : funcCall->arguments) {
            printExpression(arg.get(), indent + 1);
        }

    } else if (auto* arrAccess = dynamic_cast<const ArrayAccess*>(expr)) {
        printIndent(indent);
        std::cout << "ArrayAccess: " << arrAccess->name << std::endl;
        printExpression(arrAccess->index.get(), indent + 1);
    } else if (auto* arrLit = dynamic_cast<const ArrayLiteral*>(expr)) {
        printIndent(indent);
        std::cout << "ArrayLiteral" << std::endl;
        for (const auto& elem : arrLit->elements) {
            printExpression(elem.get(), indent + 1);
        }
    }
}

void printStatement(const Statement* stmt, int indent) {
    if (auto* varDecl = dynamic_cast<const VarDecl*>(stmt)) {
        printIndent(indent);
        std::cout << "VarDecl: " << varDecl->name << " " << varDecl->type;
        if (varDecl->isArray) {
            std::cout << "[" << varDecl->arraySize << "]";
        }

        std::cout << std::endl;
        if (varDecl->initializer) {
            printExpression(varDecl->initializer.get(), indent + 1);
        }

    } else if (auto* assignment = dynamic_cast<const Assignment*>(stmt)) {
        printIndent(indent);
        std::cout << "Assignment: " << assignment->name << std::endl;
        if (assignment->index) {
            printIndent(indent + 1);
            std::cout << "Index:" << std::endl;
            printExpression(assignment->index.get(), indent + 2);
            printIndent(indent + 1);
            std::cout << "Value:" << std::endl;
            printExpression(assignment->value.get(), indent + 2);
        } else {
            printExpression(assignment->value.get(), indent + 1);
        }

    } else if (auto* ifStmt = dynamic_cast<const IfStatement*>(stmt)) {
        printIndent(indent);
        std::cout << "IfStatement" << std::endl;
        printIndent(indent + 1);
        std::cout << "Condition:" << std::endl;
        printExpression(ifStmt->condition.get(), indent + 2);
        printIndent(indent + 1);
        std::cout << "Then:" << std::endl;
        for (const auto& s : ifStmt->thenBlock) {
            printStatement(s.get(), indent + 2);
        }

        if (!ifStmt->elseBlock.empty()) {
            printIndent(indent + 1);
            std::cout << "Else:" << std::endl;
            for (const auto& s : ifStmt->elseBlock) {
                printStatement(s.get(), indent + 2);
            }
        }

    } else if (auto* whileStmt = dynamic_cast<const WhileStatement*>(stmt)) {
        printIndent(indent);
        std::cout << "WhileStatement" << std::endl;
        printIndent(indent + 1);
        std::cout << "Condition:" << std::endl;
        printExpression(whileStmt->condition.get(), indent + 2);
        printIndent(indent + 1);
        std::cout << "Body:" << std::endl;
        for (const auto& s : whileStmt->body) {
            printStatement(s.get(), indent + 2);
        }

    } else if (auto* forStmt = dynamic_cast<const ForStatement*>(stmt)) {
        printIndent(indent);
        std::cout << "ForStatement: " << forStmt->variable << std::endl;
        printIndent(indent + 1);
        std::cout << "Start:" << std::endl;
        printExpression(forStmt->start.get(), indent + 2);
        printIndent(indent + 1);
        std::cout << "End:" << std::endl;
        printExpression(forStmt->end.get(), indent + 2);
        if (forStmt->step) {
            printIndent(indent + 1);
            std::cout << "Step:" << std::endl;
            printExpression(forStmt->step.get(), indent + 2);
        }

        printIndent(indent + 1);
        std::cout << "Body:" << std::endl;
        for (const auto& s : forStmt->body) {
            printStatement(s.get(), indent + 2);
        }

    } else if (auto* retStmt = dynamic_cast<const ReturnStatement*>(stmt)) {
        printIndent(indent);
        std::cout << "ReturnStatement" << std::endl;
        if (retStmt->value) {
            printExpression(retStmt->value.get(), indent + 1);
        }

    } else if (auto* printStmt = dynamic_cast<const PrintStatement*>(stmt)) {
        printIndent(indent);
        std::cout << "PrintStatement" << std::endl;
        printExpression(printStmt->expression.get(), indent + 1);
    } else if (auto* exprStmt =
                   dynamic_cast<const ExpressionStatement*>(stmt)) {
        printIndent(indent);
        std::cout << "ExpressionStatement" << std::endl;
        printExpression(exprStmt->expression.get(), indent + 1);
    }
}

void printAST(const Program* program) {
    std::cout << "Program" << std::endl;
    for (const auto& func : program->functions) {
        printIndent(1);
        std::cout << "FunctionDecl: " << func->name << " -> "
                  << func->returnType << std::endl;
        for (const auto& param : func->parameters) {
            printIndent(2);
            std::cout << "Param: " << param.name << " " << param.type
                      << std::endl;
        }

        for (const auto& stmt : func->body) {
            printStatement(stmt.get(), 2);
        }
    }
}

std::string readFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Could not open file: " + path);
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

void testParser(const std::string& source, const std::string& testName,
                bool printTree = false) {
    std::cout << "--- " << testName << " ---" << std::endl;
    try {
        Lexer lexer(source);
        std::vector<Token> tokens = lexer.tokenize();
        Parser parser(tokens);
        std::unique_ptr<Program> program = parser.parse();
        assert(program != nullptr);
        if (printTree) {
            std::cout << std::endl;
            printAST(program.get());
            std::cout << std::endl;
            CodeGenerator codegen;
            codegen.generate(program.get());
            codegen.disassemble(std::cout);
        }

        std::cout << "✓ OK" << std::endl;
    } catch (const std::exception& e) {
        std::cout << "✗ FAILED: " << e.what() << std::endl;
    }
}

void testSimpleFunction() {
    testParser("spell main() int {\n"
               "  cast 42\n"
               "}",
               "Простая функция");
}

void testVariableDeclaration() {
    testParser("spell main() int {\n"
               "  smn x int = 10\n"
               "  cast x\n"
               "}",
               "Объявление переменной");
}

void testBinaryOp() {
    testParser("spell main() int {\n"
               "  cast 1 + 2 * 3\n"
               "}",
               "Бинарные операции");
}

void testIfStatement() {
    testParser("spell main() int {\n"
               "  if (1 > 0) {\n"
               "    cast 1\n"
               "  } else {\n"
               "    cast 0\n"
               "  }\n"
               "}",
               "If-Else");
}

void testWhileStatement() {
    testParser("spell main() int {\n"
               "  smn i int = 0\n"
               "  while (i < 10) {\n"
               "    i = i + 1\n"
               "  }\n"
               "  cast i\n"
               "}",
               "While цикл");
}

void testForStatement() {
    testParser("spell main() int {\n"
               "  smn sum int = 0\n"
               "  for (i int: 1 => 10) {\n"
               "    sum = sum + i\n"
               "  }\n"
               "  cast sum\n"
               "}",
               "For цикл");
}

void testFunctionCall() {
    testParser("spell foo() int { cast 1 }\n"
               "spell main() int { cast foo() }",
               "Вызов функции");
}

void testArray() {
    testParser("spell main() int {\n"
               "  smn arr int[5] = {1,2,3,4,5}\n"
               "  arr[0] = 10\n"
               "  cast arr[0]\n"
               "}",
               "Массивы");
}

void testPrintStatement() {
    testParser("spell main() int {\n"
               "  print(123)\n"
               "  cast 0\n"
               "}",
               "Print оператор");
}

void testError() {
    testParser("spell main() int { cast 1 + }", "Ошибка парсинга");
}

int main(int argc, char* argv[]) {
    if (argc > 1) {
        try {
            std::string source = readFile(argv[1]);
            testParser(source, "Тест из файла: " + std::string(argv[1]), true);
        } catch (const std::exception& e) {
            std::cout << "Ошибка при чтении файла: " << e.what() << std::endl;
        }

    } else {
        std::cout << "Тестирование парсера Elder" << std::endl;
        std::cout << "==========================" << std::endl;
        testSimpleFunction();
        testVariableDeclaration();
        testBinaryOp();
        testIfStatement();
        testWhileStatement();
        testForStatement();
        testFunctionCall();
        testArray();
        testPrintStatement();
        testError();
        std::cout << "\nВсе тесты завершены." << std::endl;
    }

    return 0;
}
