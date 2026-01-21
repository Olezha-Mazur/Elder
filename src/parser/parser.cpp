#include "parser.h"
#include <stdexcept>


namespace elder {

Parser::Parser(std::vector<Token> tokens)
    : tokens_(std::move(tokens)), current_(0) {
}

std::unique_ptr<Program> Parser::parse() {
    auto program = std::make_unique<Program>();
    while (!isAtEnd()) {
        program->functions.push_back(parseFunctionDecl());
    }

    return program;
}

Token Parser::peek() const {
    return tokens_[current_];
}

Token Parser::previous() const {
    return tokens_[current_ - 1];
}

Token Parser::advance() {
    if (!isAtEnd()) {
        current_++;
    }

    return previous();
}

bool Parser::isAtEnd() const {
    return peek().type == TokenType::END_OF_FILE;
}

bool Parser::check(TokenType type) const {
    if (isAtEnd()) {
        return false;
    }
    return peek().type == type;
}

bool Parser::match(TokenType type) {
    if (check(type)) {
        advance();
        return true;
    }

    return false;
}

void Parser::error(const std::string& message) {
    Token token = peek();
    std::string error_message = "Ошибка парсинга в строке " +
                                std::to_string(token.line) + ", колонка " +
                                std::to_string(token.column) + ": " + message;
    throw std::runtime_error(error_message);
}

Token Parser::expect(TokenType type, const std::string& message) {
    if (check(type)) {
        return advance();
    }
    error(message);
    return Token();
}

std::unique_ptr<FunctionDecl> Parser::parseFunctionDecl() {
    expect(TokenType::SPELL, "Ожидалось 'spell' для объявления функции.");
    Token name = expect(TokenType::IDENTIFIER, "Ожидалось имя функции.");
    expect(TokenType::LPAREN, "Ожидалась '(' после имени функции.");
    std::vector<Parameter> params;
    if (!check(TokenType::RPAREN)) {
        do {
            Token paramName =
                expect(TokenType::IDENTIFIER, "Ожидалось имя параметра.");
            Token paramType =
                expect(TokenType::INT, "Ожидался тип параметра (int/bool).");
            bool isArray = false;
            if (match(TokenType::LBRACKET)) {
                expect(TokenType::RBRACKET,
                       "Ожидалась ']' после '[' в типе массива.");
                isArray = true;
            }

            params.emplace_back(paramName.value, paramType.value, isArray);
        } while (match(TokenType::COMMA));
    }

    expect(TokenType::RPAREN, "Ожидалась ')' после параметров.");
    Token returnType =
        expect(TokenType::INT, "Ожидался тип возвращаемого значения.");
    auto function =
        std::make_unique<FunctionDecl>(name.value, returnType.value);
    function->parameters = std::move(params);
    expect(TokenType::LBRACE, "Ожидался '{' перед телом функции.");
    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        function->body.push_back(parseStatement());
    }

    expect(TokenType::RBRACE, "Ожидался '}' после тела функции.");
    eliminateDeadCode(function->body);
    return function;
}

std::unique_ptr<Statement> Parser::parseStatement() {
    if (match(TokenType::SMN))
        return parseVarDecl();
    if (match(TokenType::IF))
        return parseIfStatement();
    if (match(TokenType::WHILE))
        return parseWhileStatement();
    if (match(TokenType::FOR))
        return parseForStatement();
    if (match(TokenType::CAST))
        return parseReturnStatement();
    if (match(TokenType::PRINT))
        return parsePrintStatement();
    return parseAssignmentOrExprStmt();
}

std::unique_ptr<Statement> Parser::parseVarDecl() {
    Token name = expect(TokenType::IDENTIFIER, "Ожидалось имя переменной.");
    Token type = expect(TokenType::INT, "Ожидался тип (int/bool).");
    auto decl = std::make_unique<VarDecl>(name.value, type.value);
    if (match(TokenType::LBRACKET)) {
        decl->isArray = true;
        Token size = expect(TokenType::NUMBER, "Ожидался размер массива.");
        decl->arraySize = std::stoi(size.value);
        expect(TokenType::RBRACKET, "Ожидалась ']' после размера массива.");
    }

    if (match(TokenType::ASSIGN)) {
        decl->initializer = parseExpression();
    }

    return decl;
}

std::unique_ptr<Statement> Parser::parseIfStatement() {
    expect(TokenType::LPAREN, "Ожидалась '(' после 'if'.");
    auto condition = parseExpression();
    expect(TokenType::RPAREN, "Ожидалась ')' после условия.");
    auto stmt = std::make_unique<IfStatement>();
    stmt->condition = std::move(condition);
    expect(TokenType::LBRACE, "Ожидался '{' перед телом 'if'.");
    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        stmt->thenBlock.push_back(parseStatement());
    }

    expect(TokenType::RBRACE, "Ожидался '}' после тела 'if'.");
    if (match(TokenType::ELSE)) {
        expect(TokenType::LBRACE, "Ожидался '{' перед телом 'else'.");
        while (!check(TokenType::RBRACE) && !isAtEnd()) {
            stmt->elseBlock.push_back(parseStatement());
        }

        expect(TokenType::RBRACE, "Ожидался '}' после тела 'else'.");
    }

    return stmt;
}

std::unique_ptr<Statement> Parser::parseWhileStatement() {
    expect(TokenType::LPAREN, "Ожидалась '(' после 'while'.");
    auto condition = parseExpression();
    expect(TokenType::RPAREN, "Ожидалась ')' после условия.");
    auto stmt = std::make_unique<WhileStatement>();
    stmt->condition = std::move(condition);
    expect(TokenType::LBRACE, "Ожидался '{' перед телом 'while'.");
    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        stmt->body.push_back(parseStatement());
    }

    expect(TokenType::RBRACE, "Ожидался '}' после тела 'while'.");
    return stmt;
}

std::unique_ptr<Statement> Parser::parseForStatement() {
    expect(TokenType::LPAREN, "Ожидалась '(' после 'for'.");
    Token varName =
        expect(TokenType::IDENTIFIER, "Ожидалось имя переменной цикла.");
    Token varType = expect(TokenType::INT, "Ожидался тип переменной цикла.");
    expect(TokenType::COLON, "Ожидался ':' после типа переменной.");
    auto stmt = std::make_unique<ForStatement>(varName.value, varType.value);
    stmt->start = parseExpression();
    if (match(TokenType::ARROW_EQ)) {
        stmt->inclusive = true;
    } else if (match(TokenType::ARROW)) {
        stmt->inclusive = false;
    } else {
        error("Ожидался '=>' или '->' в цикле for.");
    }

    stmt->end = parseExpression();
    if (match(TokenType::COLON)) {
        stmt->step = parseExpression();
    }

    expect(TokenType::RPAREN, "Ожидалась ')' после диапазона for.");
    expect(TokenType::LBRACE, "Ожидался '{' перед телом 'for'.");
    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        stmt->body.push_back(parseStatement());
    }

    expect(TokenType::RBRACE, "Ожидался '}' после тела 'for'.");
    return stmt;
}

std::unique_ptr<Statement> Parser::parseReturnStatement() {
    auto value = parseExpression();
    return std::make_unique<ReturnStatement>(std::move(value));
}

std::unique_ptr<Statement> Parser::parsePrintStatement() {
    expect(TokenType::LPAREN, "Ожидалась '(' после 'print'.");
    auto value = parseExpression();
    expect(TokenType::RPAREN, "Ожидалась ')' после выражения в 'print'.");
    return std::make_unique<PrintStatement>(std::move(value));
}

std::unique_ptr<Statement> Parser::parseAssignmentOrExprStmt() {
    auto expr = parseExpression();
    if (auto* var = dynamic_cast<Variable*>(expr.get())) {
        if (match(TokenType::ASSIGN)) {
            auto value = parseExpression();
            auto assignment =
                std::make_unique<Assignment>(var->name, std::move(value));
            return assignment;
        }
    }

    if (auto* access = dynamic_cast<ArrayAccess*>(expr.get())) {
        if (match(TokenType::ASSIGN)) {
            auto value = parseExpression();
            auto assignment =
                std::make_unique<Assignment>(access->name, std::move(value));
            assignment->index = std::move(access->index);
            return assignment;
        }
    }

    if (dynamic_cast<FunctionCall*>(expr.get())) {
        return std::make_unique<ExpressionStatement>(std::move(expr));
    }
    error("Недопустимый оператор. Ожидалось присваивание или вызов функции.");
    return nullptr;
}

std::unique_ptr<Expression> Parser::parseExpression() {
    return parseLogicalOr();
}

std::unique_ptr<Expression> Parser::parseLogicalOr() {
    auto expr = parseLogicalAnd();
    while (match(TokenType::OR)) {
        auto right = parseLogicalAnd();
        expr = std::make_unique<BinaryOp>(BinaryOpType::OR, std::move(expr),
                                          std::move(right));
    }

    return expr;
}

std::unique_ptr<Expression> Parser::parseLogicalAnd() {
    auto expr = parseEquality();
    while (match(TokenType::AND)) {
        auto right = parseEquality();
        expr = std::make_unique<BinaryOp>(BinaryOpType::AND, std::move(expr),
                                          std::move(right));
    }

    return expr;
}

std::unique_ptr<Expression> Parser::parseEquality() {
    auto expr = parseComparison();
    while (match(TokenType::EQ) || match(TokenType::NE)) {
        TokenType op = previous().type;
        auto right = parseComparison();
        BinaryOpType opType =
            (op == TokenType::EQ) ? BinaryOpType::EQ : BinaryOpType::NE;
        expr = std::make_unique<BinaryOp>(opType, std::move(expr),
                                          std::move(right));
        expr = foldConstants(std::move(expr));
    }

    return expr;
}

std::unique_ptr<Expression> Parser::parseComparison() {
    auto expr = parseTerm();
    while (match(TokenType::LT) || match(TokenType::GT) ||
           match(TokenType::LE) || match(TokenType::GE)) {
        TokenType op = previous().type;
        auto right = parseTerm();
        BinaryOpType opType;
        if (op == TokenType::LT)
            opType = BinaryOpType::LT;
        else if (op == TokenType::GT)
            opType = BinaryOpType::GT;
        else if (op == TokenType::LE)
            opType = BinaryOpType::LE;
        else
            opType = BinaryOpType::GE;
        expr = std::make_unique<BinaryOp>(opType, std::move(expr),
                                          std::move(right));
        expr = foldConstants(std::move(expr));
    }

    return expr;
}

std::unique_ptr<Expression> Parser::parseTerm() {
    auto expr = parseFactor();
    while (match(TokenType::PLUS) || match(TokenType::MINUS)) {
        TokenType op = previous().type;
        auto right = parseFactor();
        BinaryOpType opType =
            (op == TokenType::PLUS) ? BinaryOpType::ADD : BinaryOpType::SUB;
        expr = std::make_unique<BinaryOp>(opType, std::move(expr),
                                          std::move(right));
        expr = foldConstants(std::move(expr));
    }

    return expr;
}

std::unique_ptr<Expression> Parser::parseFactor() {
    auto expr = parseUnary();
    while (match(TokenType::STAR) || match(TokenType::SLASH) ||
           match(TokenType::PERCENT)) {
        TokenType op = previous().type;
        auto right = parseUnary();
        BinaryOpType opType;
        if (op == TokenType::STAR)
            opType = BinaryOpType::MUL;
        else if (op == TokenType::SLASH)
            opType = BinaryOpType::DIV;
        else
            opType = BinaryOpType::MOD;
        expr = std::make_unique<BinaryOp>(opType, std::move(expr),
                                          std::move(right));
        expr = foldConstants(std::move(expr));
    }

    return expr;
}

std::unique_ptr<Expression> Parser::parseUnary() {
    if (match(TokenType::MINUS) || match(TokenType::NOT)) {
        TokenType op = previous().type;
        auto operand = parseUnary();
        UnaryOpType opType =
            (op == TokenType::MINUS) ? UnaryOpType::NEG : UnaryOpType::NOT;
        auto unaryExpr = std::make_unique<UnaryOp>(opType, std::move(operand));
        return foldConstants(std::move(unaryExpr));
    }

    return parsePrimary();
}

std::unique_ptr<Expression> Parser::parsePrimary() {
    if (match(TokenType::NUMBER)) {
        return std::make_unique<IntLiteral>(std::stoi(previous().value));
    }
    if (match(TokenType::IDENTIFIER)) {
        std::string name = previous().value;
        if (match(TokenType::LPAREN)) {
            auto call = std::make_unique<FunctionCall>(name);
            if (!check(TokenType::RPAREN)) {
                do {
                    call->arguments.push_back(parseExpression());
                } while (match(TokenType::COMMA));
            }

            expect(TokenType::RPAREN,
                   "Ожидалась ')' после аргументов функции.");
            return call;
        }

        if (match(TokenType::LBRACKET)) {
            auto index = parseExpression();
            expect(TokenType::RBRACKET, "Ожидалась ']' после индекса массива.");
            return std::make_unique<ArrayAccess>(name, std::move(index));
        }

        return std::make_unique<Variable>(name);
    }

    if (match(TokenType::LPAREN)) {
        auto expr = parseExpression();
        expect(TokenType::RPAREN, "Ожидалась ')' после выражения.");
        return expr;
    }

    if (match(TokenType::LBRACE)) {
        return parseArrayLiteral();
    }
    error("Ожидалось выражение.");
    return nullptr;
}

std::unique_ptr<Expression> Parser::parseArrayLiteral() {
    auto arrayLit = std::make_unique<ArrayLiteral>();
    if (!check(TokenType::RBRACE)) {
        do {
            arrayLit->elements.push_back(parseExpression());
        } while (match(TokenType::COMMA));
    }

    expect(TokenType::RBRACE, "Ожидалась '}' после элементов массива.");
    return arrayLit;
}

std::unique_ptr<Expression>
Parser::foldConstants(std::unique_ptr<Expression> expr) {
    if (auto* binOp = dynamic_cast<BinaryOp*>(expr.get())) {
        auto* leftLit = dynamic_cast<IntLiteral*>(binOp->left.get());
        auto* rightLit = dynamic_cast<IntLiteral*>(binOp->right.get());

        if (leftLit && rightLit) {
            int leftVal = leftLit->value;
            int rightVal = rightLit->value;
            int result = 0;
            bool canFold = true;

            switch (binOp->op) {
            case BinaryOpType::ADD:
                result = leftVal + rightVal;
                break;
            case BinaryOpType::SUB:
                result = leftVal - rightVal;
                break;
            case BinaryOpType::MUL:
                result = leftVal * rightVal;
                break;
            case BinaryOpType::DIV:
                if (rightVal != 0) {
                    result = leftVal / rightVal;
                } else {
                    canFold = false;
                }
                break;
            case BinaryOpType::MOD:
                if (rightVal != 0) {
                    result = leftVal % rightVal;
                } else {
                    canFold = false;
                }
                break;
            case BinaryOpType::EQ:
                result = (leftVal == rightVal) ? 1 : 0;
                break;
            case BinaryOpType::NE:
                result = (leftVal != rightVal) ? 1 : 0;
                break;
            case BinaryOpType::LT:
                result = (leftVal < rightVal) ? 1 : 0;
                break;
            case BinaryOpType::GT:
                result = (leftVal > rightVal) ? 1 : 0;
                break;
            case BinaryOpType::LE:
                result = (leftVal <= rightVal) ? 1 : 0;
                break;
            case BinaryOpType::GE:
                result = (leftVal >= rightVal) ? 1 : 0;
                break;
            case BinaryOpType::AND:
                result = (leftVal && rightVal) ? 1 : 0;
                break;
            case BinaryOpType::OR:
                result = (leftVal || rightVal) ? 1 : 0;
                break;
            default:
                canFold = false;
            }

            if (canFold) {
                return std::make_unique<IntLiteral>(result);
            }
        }
    }

    if (auto* unaryOp = dynamic_cast<UnaryOp*>(expr.get())) {
        auto* operandLit = dynamic_cast<IntLiteral*>(unaryOp->operand.get());

        if (operandLit) {
            int value = operandLit->value;
            int result = 0;

            switch (unaryOp->op) {
            case UnaryOpType::NEG:
                result = -value;
                break;
            case UnaryOpType::NOT:
                result = !value ? 1 : 0;
                break;
            }

            return std::make_unique<IntLiteral>(result);
        }
    }

    return expr;
}

bool Parser::isConstantTrue(const Expression* expr) {
    if (auto* lit = dynamic_cast<const IntLiteral*>(expr)) {
        return lit->value != 0;
    }
    return false;
}

bool Parser::isConstantFalse(const Expression* expr) {
    if (auto* lit = dynamic_cast<const IntLiteral*>(expr)) {
        return lit->value == 0;
    }
    return false;
}

void Parser::eliminateDeadCode(std::vector<std::unique_ptr<Statement>>& stmts) {
    for (size_t i = 0; i < stmts.size(); ++i) {
        if (dynamic_cast<ReturnStatement*>(stmts[i].get())) {
            if (i + 1 < stmts.size()) {
                stmts.erase(stmts.begin() + i + 1, stmts.end());
            }
            break;
        }

        if (auto* ifStmt = dynamic_cast<IfStatement*>(stmts[i].get())) {
            if (isConstantTrue(ifStmt->condition.get())) {
                auto thenBlock = std::move(ifStmt->thenBlock);
                eliminateDeadCode(thenBlock);
                stmts.erase(stmts.begin() + i);
                stmts.insert(stmts.begin() + i,
                             std::make_move_iterator(thenBlock.begin()),
                             std::make_move_iterator(thenBlock.end()));
                i += thenBlock.size() - 1;
                continue;
            } else if (isConstantFalse(ifStmt->condition.get())) {
                if (!ifStmt->elseBlock.empty()) {
                    auto elseBlock = std::move(ifStmt->elseBlock);
                    eliminateDeadCode(elseBlock);
                    stmts.erase(stmts.begin() + i);
                    stmts.insert(stmts.begin() + i,
                                 std::make_move_iterator(elseBlock.begin()),
                                 std::make_move_iterator(elseBlock.end()));
                    i += elseBlock.size() - 1;
                } else {
                    stmts.erase(stmts.begin() + i);
                    --i;
                }
                continue;
            } else {
                eliminateDeadCode(ifStmt->thenBlock);
                eliminateDeadCode(ifStmt->elseBlock);
            }
        }

        if (auto* whileStmt = dynamic_cast<WhileStatement*>(stmts[i].get())) {
            if (isConstantFalse(whileStmt->condition.get())) {
                stmts.erase(stmts.begin() + i);
                --i;
                continue;
            }
            eliminateDeadCode(whileStmt->body);
        }

        if (auto* forStmt = dynamic_cast<ForStatement*>(stmts[i].get())) {
            eliminateDeadCode(forStmt->body);
        }
    }
}

} // namespace elder
