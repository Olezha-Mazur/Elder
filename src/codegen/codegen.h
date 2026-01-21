#ifndef CODEGEN_H
#define CODEGEN_H
#include "../parser/ast.h"
#include "opcodes.h"
#include <cstdint>
#include <map>
#include <string>
#include <vector>


namespace elder {


struct FunctionInfo {
    std::string name;
    int entryAddr;
    int arity;
    int localCount;
    FunctionInfo(const std::string& n, int addr, int a, int locals = 10)
        : name(n), entryAddr(addr), arity(a), localCount(locals) {
    }
};

class CodeGenerator {
  private:

    std::vector<uint8_t> bytecode;
    std::map<std::string, int> localVars;
    std::vector<FunctionInfo> functions;
    int nextLocalSlot;
    int currentFunctionParams;
    void emit(uint8_t byte);
    void emitInt16(int16_t value);
    void emitInt32(int32_t value);
    int currentAddress() const;
    void patchInt16(int addr, int16_t value);
    void genExpression(const Expression* expr);
    void genStatement(const Statement* stmt);
    void genIntLiteral(const IntLiteral* node);
    void genVariable(const Variable* node);
    void genBinaryOp(const BinaryOp* node);
    void genUnaryOp(const UnaryOp* node);
    void genFunctionCall(const FunctionCall* node);
    void genArrayAccess(const ArrayAccess* node);
    void genArrayLiteral(const ArrayLiteral* node);
    void genVarDecl(const VarDecl* node);
    void genAssignment(const Assignment* node);
    void genIfStatement(const IfStatement* node);
    void genWhileStatement(const WhileStatement* node);
    void genForStatement(const ForStatement* node);
    void genReturnStatement(const ReturnStatement* node);
    void genPrintStatement(const PrintStatement* node);
    void genExpressionStatement(const ExpressionStatement* node);
    int findFunctionAddress(const std::string& name) const;
    bool
    endsWithReturn(const std::vector<std::unique_ptr<Statement>>& stmts) const;

  public:

    CodeGenerator();
    ~CodeGenerator() = default;
    void generate(const Program* program);
    const std::vector<uint8_t>& getBytecode() const {
        return bytecode;
    }
    const std::vector<FunctionInfo>& getFunctions() const {
        return functions;
    }
    void writeBytecodeFile(const std::string& filename) const;
    void disassemble(std::ostream& out) const;
};
} // namespace elder

#endif