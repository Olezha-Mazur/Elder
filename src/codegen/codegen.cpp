#include "codegen.h"
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>


namespace elder {

CodeGenerator::CodeGenerator() : nextLocalSlot(0), currentFunctionParams(0) {
}

void CodeGenerator::emit(uint8_t byte) {
    bytecode.push_back(byte);
}

void CodeGenerator::emitInt16(int16_t value) {
    bytecode.push_back(value & 0xFF);
    bytecode.push_back((value >> 8) & 0xFF);
}

void CodeGenerator::emitInt32(int32_t value) {
    bytecode.push_back(value & 0xFF);
    bytecode.push_back((value >> 8) & 0xFF);
    bytecode.push_back((value >> 16) & 0xFF);
    bytecode.push_back((value >> 24) & 0xFF);
}

int CodeGenerator::currentAddress() const {
    return static_cast<int>(bytecode.size());
}

void CodeGenerator::patchInt16(int addr, int16_t value) {
    bytecode[addr] = value & 0xFF;
    bytecode[addr + 1] = (value >> 8) & 0xFF;
}

int CodeGenerator::findFunctionAddress(const std::string& name) const {
    for (const auto& func : functions) {
        if (func.name == name) {
            return func.entryAddr;
        }
    }

    throw std::runtime_error("Function not found: " + name);
}

bool CodeGenerator::endsWithReturn(
    const std::vector<std::unique_ptr<Statement>>& stmts) const {
    if (stmts.empty())
        return false;
    return dynamic_cast<const ReturnStatement*>(stmts.back().get()) != nullptr;
}

void CodeGenerator::genIntLiteral(const IntLiteral* node) {
    emit(OP_ICONST);
    emitInt32(node->value);
}

void CodeGenerator::genVariable(const Variable* node) {
    auto it = localVars.find(node->name);
    if (it == localVars.end()) {
        throw std::runtime_error("Variable not found: " + node->name);
    }

    emit(OP_LOAD);
    emit(it->second);
}

void CodeGenerator::genBinaryOp(const BinaryOp* node) {
    genExpression(node->left.get());
    genExpression(node->right.get());
    switch (node->op) {
    case BinaryOpType::ADD:
        emit(OP_ADD);
        break;
    case BinaryOpType::SUB:
        emit(OP_SUB);
        break;
    case BinaryOpType::MUL:
        emit(OP_MUL);
        break;
    case BinaryOpType::DIV:
        emit(OP_DIV);
        break;
    case BinaryOpType::MOD:
        emit(OP_MOD);
        break;
    case BinaryOpType::EQ:
        emit(OP_CMPEQ);
        break;
    case BinaryOpType::NE:
        emit(OP_CMPNE);
        break;
    case BinaryOpType::LT:
        emit(OP_CMPLT);
        break;
    case BinaryOpType::GT:
        emit(OP_CMPGT);
        break;
    case BinaryOpType::LE:
        emit(OP_CMPLE);
        break;
    case BinaryOpType::GE:
        emit(OP_CMPGE);
        break;
    case BinaryOpType::AND:
        emit(OP_MUL);
        break;
    case BinaryOpType::OR:
        emit(OP_ADD);
        emit(OP_ICONST);
        emitInt32(0);
        emit(OP_CMPNE);
        break;
    }
}

void CodeGenerator::genUnaryOp(const UnaryOp* node) {
    genExpression(node->operand.get());
    switch (node->op) {
    case UnaryOpType::NEG:
        emit(OP_NEG);
        break;
    case UnaryOpType::NOT:
        emit(OP_ICONST);
        emitInt32(0);
        emit(OP_CMPEQ);
        break;
    }
}

void CodeGenerator::genFunctionCall(const FunctionCall* node) {
    for (const auto& arg : node->arguments) {
        genExpression(arg.get());
    }

    int funcAddr = findFunctionAddress(node->name);
    emit(OP_CALL);
    emitInt32(funcAddr);
}

void CodeGenerator::genArrayAccess(const ArrayAccess* node) {
    auto it = localVars.find(node->name);
    if (it == localVars.end()) {
        throw std::runtime_error("Array variable not found: " + node->name);
    }

    emit(OP_LOAD);
    emit(it->second);
    genExpression(node->index.get());
    emit(OP_ALOAD);
}

void CodeGenerator::genArrayLiteral(const ArrayLiteral* node) {
    throw std::runtime_error("ArrayLiteral should be handled in VarDecl");
}

void CodeGenerator::genExpression(const Expression* expr) {
    if (auto* intLit = dynamic_cast<const IntLiteral*>(expr)) {
        genIntLiteral(intLit);
    } else if (auto* var = dynamic_cast<const Variable*>(expr)) {
        genVariable(var);
    } else if (auto* binOp = dynamic_cast<const BinaryOp*>(expr)) {
        genBinaryOp(binOp);
    } else if (auto* unOp = dynamic_cast<const UnaryOp*>(expr)) {
        genUnaryOp(unOp);
    } else if (auto* funcCall = dynamic_cast<const FunctionCall*>(expr)) {
        genFunctionCall(funcCall);
    } else if (auto* arrAccess = dynamic_cast<const ArrayAccess*>(expr)) {
        genArrayAccess(arrAccess);
    } else if (auto* arrLit = dynamic_cast<const ArrayLiteral*>(expr)) {
        genArrayLiteral(arrLit);
    } else {
        throw std::runtime_error("Unknown expression type");
    }
}

void CodeGenerator::genVarDecl(const VarDecl* node) {
    int slot = nextLocalSlot++;
    localVars[node->name] = slot;
    if (node->initializer) {
        if (node->isArray) {
            emit(OP_ICONST);
            emitInt32(node->arraySize);
            emit(OP_NEWARR);
            emit(OP_STORE);
            emit(slot);
            if (auto* arrLit = dynamic_cast<const ArrayLiteral*>(
                    node->initializer.get())) {
                for (size_t i = 0; i < arrLit->elements.size(); i++) {
                    emit(OP_LOAD);
                    emit(slot);
                    emit(OP_ICONST);
                    emitInt32(i);
                    genExpression(arrLit->elements[i].get());
                    emit(OP_ASTORE);
                }
            }

        } else {
            genExpression(node->initializer.get());
            emit(OP_STORE);
            emit(slot);
        }
    }
}

void CodeGenerator::genAssignment(const Assignment* node) {
    auto it = localVars.find(node->name);
    if (it == localVars.end()) {
        throw std::runtime_error("Variable not found: " + node->name);
    }

    int slot = it->second;
    if (node->index) {
        emit(OP_LOAD);
        emit(slot);
        genExpression(node->index.get());
        genExpression(node->value.get());
        emit(OP_ASTORE);
    } else {
        genExpression(node->value.get());
        emit(OP_STORE);
        emit(slot);
    }
}

void CodeGenerator::genIfStatement(const IfStatement* node) {
    genExpression(node->condition.get());
    emit(OP_JZ);
    int elseJumpAddr = currentAddress();
    emitInt16(0);
    for (const auto& stmt : node->thenBlock) {
        genStatement(stmt.get());
    }

    emit(OP_JMP);
    int endJumpAddr = currentAddress();
    emitInt16(0);
    int elseAddr = currentAddress();
    int elseOffset = elseAddr - elseJumpAddr - 2;
    patchInt16(elseJumpAddr, elseOffset);
    for (const auto& stmt : node->elseBlock) {
        genStatement(stmt.get());
    }

    int endAddr = currentAddress();
    int endOffset = endAddr - endJumpAddr - 2;
    patchInt16(endJumpAddr, endOffset);
}

void CodeGenerator::genWhileStatement(const WhileStatement* node) {
    int loopStart = currentAddress();
    genExpression(node->condition.get());
    emit(OP_JZ);
    int exitJumpAddr = currentAddress();
    emitInt16(0);
    for (const auto& stmt : node->body) {
        genStatement(stmt.get());
    }

    emit(OP_JMP);
    int backOffset = loopStart - currentAddress() - 2;
    emitInt16(backOffset);
    int exitAddr = currentAddress();
    int exitOffset = exitAddr - exitJumpAddr - 2;
    patchInt16(exitJumpAddr, exitOffset);
}

void CodeGenerator::genForStatement(const ForStatement* node) {
    int varSlot = nextLocalSlot++;
    localVars[node->variable] = varSlot;
    genExpression(node->start.get());
    emit(OP_STORE);
    emit(varSlot);
    int loopStart = currentAddress();
    emit(OP_LOAD);
    emit(varSlot);
    genExpression(node->end.get());
    emit(OP_CMPGT);
    emit(OP_JZ);
    int bodyJumpAddr = currentAddress();
    emitInt16(0);
    emit(OP_JMP);
    int exitJumpAddr = currentAddress();
    emitInt16(0);
    int bodyAddr = currentAddress();
    int bodyOffset = bodyAddr - bodyJumpAddr - 2;
    patchInt16(bodyJumpAddr, bodyOffset);
    for (const auto& stmt : node->body) {
        genStatement(stmt.get());
    }

    emit(OP_LOAD);
    emit(varSlot);
    if (node->step) {
        genExpression(node->step.get());
    } else {
        emit(OP_ICONST);
        emitInt32(1);
    }

    emit(OP_ADD);
    emit(OP_STORE);
    emit(varSlot);
    emit(OP_JMP);
    int backOffset = loopStart - currentAddress() - 2;
    emitInt16(backOffset);
    int exitAddr = currentAddress();
    int exitOffset = exitAddr - exitJumpAddr - 2;
    patchInt16(exitJumpAddr, exitOffset);
}

void CodeGenerator::genReturnStatement(const ReturnStatement* node) {
    if (node->value) {
        genExpression(node->value.get());
    }

    emit(OP_RET);
    emit(currentFunctionParams);
}

void CodeGenerator::genPrintStatement(const PrintStatement* node) {
    genExpression(node->expression.get());
    emit(OP_PRINT);
}

void CodeGenerator::genExpressionStatement(const ExpressionStatement* node) {
    genExpression(node->expression.get());
    emit(OP_POP);
}

void CodeGenerator::genStatement(const Statement* stmt) {
    if (auto* varDecl = dynamic_cast<const VarDecl*>(stmt)) {
        genVarDecl(varDecl);
    } else if (auto* assignment = dynamic_cast<const Assignment*>(stmt)) {
        genAssignment(assignment);
    } else if (auto* ifStmt = dynamic_cast<const IfStatement*>(stmt)) {
        genIfStatement(ifStmt);
    } else if (auto* whileStmt = dynamic_cast<const WhileStatement*>(stmt)) {
        genWhileStatement(whileStmt);
    } else if (auto* forStmt = dynamic_cast<const ForStatement*>(stmt)) {
        genForStatement(forStmt);
    } else if (auto* retStmt = dynamic_cast<const ReturnStatement*>(stmt)) {
        genReturnStatement(retStmt);
    } else if (auto* printStmt = dynamic_cast<const PrintStatement*>(stmt)) {
        genPrintStatement(printStmt);
    } else if (auto* exprStmt =
                   dynamic_cast<const ExpressionStatement*>(stmt)) {
        genExpressionStatement(exprStmt);
    } else {
        throw std::runtime_error("Unknown statement type");
    }
}

void CodeGenerator::generate(const Program* program) {
    for (const auto& func : program->functions) {
        int entryPoint = currentAddress();
        functions.push_back(
            FunctionInfo(func->name, entryPoint, func->parameters.size(), 10));
        localVars.clear();
        nextLocalSlot = 0;
        currentFunctionParams = func->parameters.size();
        for (const auto& param : func->parameters) {
            localVars[param.name] = nextLocalSlot++;
        }

        for (const auto& stmt : func->body) {
            genStatement(stmt.get());
        }

        if (!endsWithReturn(func->body)) {
            emit(OP_RET);
            emit(currentFunctionParams);
        }

        functions.back().localCount = nextLocalSlot;
    }

    emit(OP_HALT);
}

void CodeGenerator::writeBytecodeFile(const std::string& filename) const {
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file for writing: " + filename);
    }

    file.put(0x41);
    file.put(0x52);
    file.put(0x43);
    file.put(0x56);
    file.put(1);
    file.put(0);
    uint32_t funcCount = functions.size();
    file.write(reinterpret_cast<const char*>(&funcCount), 4);
    for (const auto& func : functions) {
        uint16_t nameLen = func.name.length();
        file.write(reinterpret_cast<const char*>(&nameLen), 2);
        file.write(func.name.c_str(), nameLen);
        file.put(func.arity);
        uint32_t addr = func.entryAddr;
        file.write(reinterpret_cast<const char*>(&addr), 4);
    }

    uint32_t codeSize = bytecode.size();
    file.write(reinterpret_cast<const char*>(&codeSize), 4);
    file.write(reinterpret_cast<const char*>(bytecode.data()), bytecode.size());
    file.close();
}

void CodeGenerator::disassemble(std::ostream& out) const {
    out << "=== DISASSEMBLY ===" << std::endl;
    out << std::endl;
    out << "Function Table:" << std::endl;
    for (const auto& func : functions) {
        out << "  " << func.name << " (arity: " << func.arity << ", entry: 0x"
            << std::hex << std::setw(4) << std::setfill('0') << func.entryAddr
            << ")" << std::dec << std::endl;
    }

    out << std::endl;
    out << "Code:" << std::endl;
    size_t i = 0;
    while (i < bytecode.size()) {
        size_t startAddr = i;
        out << "0x" << std::hex << std::setw(4) << std::setfill('0') << i
            << ":  ";
        uint8_t opcode = bytecode[i++];
        std::vector<uint8_t> instrBytes;
        instrBytes.push_back(opcode);
        size_t tempI = i;
        switch (opcode) {
        case OP_ICONST:
            for (int j = 0; j < 4; j++) {
                if (tempI < bytecode.size()) {
                    instrBytes.push_back(bytecode[tempI++]);
                }
            }

            break;
        case OP_LOAD:
        case OP_STORE:
        case OP_RET:
            if (tempI < bytecode.size()) {
                instrBytes.push_back(bytecode[tempI++]);
            }

            break;
        case OP_JMP:
        case OP_JZ:
        case OP_JNZ:
            for (int j = 0; j < 2; j++) {
                if (tempI < bytecode.size()) {
                    instrBytes.push_back(bytecode[tempI++]);
                }
            }

            break;
        case OP_CALL:
            for (int j = 0; j < 4; j++) {
                if (tempI < bytecode.size()) {
                    instrBytes.push_back(bytecode[tempI++]);
                }
            }

            break;
        default:
            break;
        }

        for (const auto& byte : instrBytes) {
            out << std::hex << std::setw(2) << std::setfill('0') << (int)byte
                << " ";
        }

        for (size_t j = instrBytes.size(); j < 5; j++) {
            out << "   ";
        }

        out << "  " << std::dec << getOpcodeName(opcode);
        switch (opcode) {
        case OP_ICONST: {
            int32_t value;
            std::memcpy(&value, &bytecode[i], 4);
            out << " " << value;
            i += 4;
            break;
        }

        case OP_LOAD:
        case OP_STORE:
        case OP_RET:
            out << " " << (int)bytecode[i++];
            break;
        case OP_JMP:
        case OP_JZ:
        case OP_JNZ: {
            int16_t offset;
            std::memcpy(&offset, &bytecode[i], 2);
            out << " " << std::showpos << offset << std::noshowpos;
            i += 2;
            break;
        }

        case OP_CALL: {
            int32_t addr;
            std::memcpy(&addr, &bytecode[i], 4);
            out << " 0x" << std::hex << addr << std::dec;
            i += 4;
            break;
        }

        default:
            break;
        }

        out << std::endl;
    }
}

} // namespace elder
