#ifndef AST_H
#define AST_H
#include "../lexer/token.h"
#include <memory>
#include <string>
#include <vector>


namespace elder {

enum class BinaryOpType {
    ADD,
    SUB,
    MUL,
    DIV,
    MOD,
    EQ,
    NE,
    LT,
    GT,
    LE,
    GE,
    AND,
    OR
};
enum class UnaryOpType { NEG, NOT };

class ASTNode {
  public:

    virtual ~ASTNode() = default;
};

class Expression : public ASTNode {
  public:

    virtual ~Expression() = default;
};

class Statement : public ASTNode {
  public:

    virtual ~Statement() = default;
};

class IntLiteral : public Expression {
  public:

    int value;
    IntLiteral(int v) : value(v) {
    }
};

class Variable : public Expression {
  public:

    std::string name;
    Variable(const std::string& n) : name(n) {
    }
};

class BinaryOp : public Expression {
  public:

    BinaryOpType op;
    std::unique_ptr<Expression> left;
    std::unique_ptr<Expression> right;
    BinaryOp(BinaryOpType o, std::unique_ptr<Expression> l,
             std::unique_ptr<Expression> r)
        : op(o), left(std::move(l)), right(std::move(r)) {
    }
};

class UnaryOp : public Expression {
  public:

    UnaryOpType op;
    std::unique_ptr<Expression> operand;
    UnaryOp(UnaryOpType o, std::unique_ptr<Expression> e)
        : op(o), operand(std::move(e)) {
    }
};

class FunctionCall : public Expression {
  public:

    std::string name;
    std::vector<std::unique_ptr<Expression>> arguments;
    FunctionCall(const std::string& n) : name(n) {
    }
};

class ArrayAccess : public Expression {
  public:

    std::string name;
    std::unique_ptr<Expression> index;
    ArrayAccess(const std::string& n, std::unique_ptr<Expression> i)
        : name(n), index(std::move(i)) {
    }
};

class ArrayLiteral : public Expression {
  public:

    std::vector<std::unique_ptr<Expression>> elements;
};

class VarDecl : public Statement {
  public:

    std::string name;
    std::string type;
    bool isArray;
    int arraySize;
    std::unique_ptr<Expression> initializer;
    VarDecl(const std::string& n, const std::string& t)
        : name(n), type(t), isArray(false), arraySize(0) {
    }
};

class Assignment : public Statement {
  public:

    std::string name;
    std::unique_ptr<Expression> index;
    std::unique_ptr<Expression> value;
    Assignment(const std::string& n, std::unique_ptr<Expression> v)
        : name(n), value(std::move(v)) {
    }
};

class IfStatement : public Statement {
  public:

    std::unique_ptr<Expression> condition;
    std::vector<std::unique_ptr<Statement>> thenBlock;
    std::vector<std::unique_ptr<Statement>> elseBlock;
};

class WhileStatement : public Statement {
  public:

    std::unique_ptr<Expression> condition;
    std::vector<std::unique_ptr<Statement>> body;
};

class ForStatement : public Statement {
  public:

    std::string variable;
    std::string type;
    std::unique_ptr<Expression> start;
    std::unique_ptr<Expression> end;
    std::unique_ptr<Expression> step;
    bool inclusive;
    std::vector<std::unique_ptr<Statement>> body;
    ForStatement(const std::string& v, const std::string& t)
        : variable(v), type(t), inclusive(true) {
    }
};

class ReturnStatement : public Statement {
  public:

    std::unique_ptr<Expression> value;
    ReturnStatement(std::unique_ptr<Expression> v) : value(std::move(v)) {
    }
};

class PrintStatement : public Statement {
  public:

    std::unique_ptr<Expression> expression;
    PrintStatement(std::unique_ptr<Expression> e) : expression(std::move(e)) {
    }
};

class ExpressionStatement : public Statement {
  public:

    std::unique_ptr<Expression> expression;
    ExpressionStatement(std::unique_ptr<Expression> e)
        : expression(std::move(e)) {
    }
};

struct Parameter {
    std::string name;
    std::string type;
    bool isArray;
    Parameter(const std::string& n, const std::string& t, bool arr = false)
        : name(n), type(t), isArray(arr) {
    }
};

class FunctionDecl : public ASTNode {
  public:

    std::string name;
    std::vector<Parameter> parameters;
    std::string returnType;
    std::vector<std::unique_ptr<Statement>> body;
    FunctionDecl(const std::string& n, const std::string& rt)
        : name(n), returnType(rt) {
    }
};

class Program : public ASTNode {
  public:

    std::vector<std::unique_ptr<FunctionDecl>> functions;
};
} // namespace elder

#endif