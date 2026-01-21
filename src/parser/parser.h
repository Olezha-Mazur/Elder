#ifndef PARSER_H
#define PARSER_H
#include "../lexer/lexer.h"
#include "ast.h"
#include <memory>
#include <vector>


namespace elder {


class Parser {
  public:

    explicit Parser(std::vector<Token> tokens);
    std::unique_ptr<Program> parse();

  private:

    std::vector<Token> tokens_;
    size_t current_;
    Token peek() const;
    Token previous() const;
    Token advance();
    bool isAtEnd() const;
    bool check(TokenType type) const;
    bool match(TokenType type);
    Token expect(TokenType type, const std::string& message);
    void error(const std::string& message);
    std::unique_ptr<FunctionDecl> parseFunctionDecl();
    std::unique_ptr<Statement> parseStatement();
    std::unique_ptr<Statement> parseVarDecl();
    std::unique_ptr<Statement> parseIfStatement();
    std::unique_ptr<Statement> parseWhileStatement();
    std::unique_ptr<Statement> parseForStatement();
    std::unique_ptr<Statement> parseReturnStatement();
    std::unique_ptr<Statement> parsePrintStatement();
    std::unique_ptr<Statement> parseAssignmentOrExprStmt();
    std::unique_ptr<Expression> parseExpression();
    std::unique_ptr<Expression> parseLogicalOr();
    std::unique_ptr<Expression> parseLogicalAnd();
    std::unique_ptr<Expression> parseEquality();
    std::unique_ptr<Expression> parseComparison();
    std::unique_ptr<Expression> parseTerm();
    std::unique_ptr<Expression> parseFactor();
    std::unique_ptr<Expression> parseUnary();
    std::unique_ptr<Expression> parsePrimary();
    std::unique_ptr<Expression> parseArrayLiteral();
    std::unique_ptr<Expression> foldConstants(std::unique_ptr<Expression> expr);
    void eliminateDeadCode(std::vector<std::unique_ptr<Statement>>& stmts);
    bool isConstantTrue(const Expression* expr);
    bool isConstantFalse(const Expression* expr);
};
} // namespace elder

#endif