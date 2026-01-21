#ifndef TOKEN_H
#define TOKEN_H
#include <ostream>
#include <string>


namespace elder {

enum class TokenType {
    SPELL,
    SMN,
    CAST,
    IF,
    ELSE,
    WHILE,
    FOR,
    PRINT,
    INT,
    BOOL,
    NUMBER,
    IDENTIFIER,
    PLUS,
    MINUS,
    STAR,
    SLASH,
    PERCENT,
    EQ,
    NE,
    LT,
    GT,
    LE,
    GE,
    AND,
    OR,
    NOT,
    ASSIGN,
    ARROW_EQ,
    ARROW,
    LPAREN,
    RPAREN,
    LBRACE,
    RBRACE,
    LBRACKET,
    RBRACKET,
    COMMA,
    COLON,
    END_OF_FILE,
    INVALID
};

struct Token {
    TokenType type;
    std::string value;
    int line;
    int column;
    Token() : type(TokenType::INVALID), line(0), column(0) {
    }

    Token(TokenType t, const std::string& v, int l, int c)
        : type(t), value(v), line(l), column(c) {
    }

    Token(TokenType t, int l, int c) : type(t), value(""), line(l), column(c) {
    }
};
inline std::string tokenTypeToString(TokenType type) {
    switch (type) {
    case TokenType::SPELL:
        return "SPELL";
    case TokenType::SMN:
        return "SMN";
    case TokenType::CAST:
        return "CAST";
    case TokenType::IF:
        return "IF";
    case TokenType::ELSE:
        return "ELSE";
    case TokenType::WHILE:
        return "WHILE";
    case TokenType::FOR:
        return "FOR";
    case TokenType::PRINT:
        return "PRINT";
    case TokenType::INT:
        return "INT";
    case TokenType::BOOL:
        return "BOOL";
    case TokenType::NUMBER:
        return "NUMBER";
    case TokenType::IDENTIFIER:
        return "IDENTIFIER";
    case TokenType::PLUS:
        return "PLUS";
    case TokenType::MINUS:
        return "MINUS";
    case TokenType::STAR:
        return "STAR";
    case TokenType::SLASH:
        return "SLASH";
    case TokenType::PERCENT:
        return "PERCENT";
    case TokenType::EQ:
        return "EQ";
    case TokenType::NE:
        return "NE";
    case TokenType::LT:
        return "LT";
    case TokenType::GT:
        return "GT";
    case TokenType::LE:
        return "LE";
    case TokenType::GE:
        return "GE";
    case TokenType::AND:
        return "AND";
    case TokenType::OR:
        return "OR";
    case TokenType::NOT:
        return "NOT";
    case TokenType::ASSIGN:
        return "ASSIGN";
    case TokenType::ARROW_EQ:
        return "ARROW_EQ";
    case TokenType::ARROW:
        return "ARROW";
    case TokenType::LPAREN:
        return "LPAREN";
    case TokenType::RPAREN:
        return "RPAREN";
    case TokenType::LBRACE:
        return "LBRACE";
    case TokenType::RBRACE:
        return "RBRACE";
    case TokenType::LBRACKET:
        return "LBRACKET";
    case TokenType::RBRACKET:
        return "RBRACKET";
    case TokenType::COMMA:
        return "COMMA";
    case TokenType::COLON:
        return "COLON";
    case TokenType::END_OF_FILE:
        return "EOF";
    case TokenType::INVALID:
        return "INVALID";
    default:
        return "UNKNOWN";
    }
}

inline std::ostream& operator<<(std::ostream& os, const Token& token) {
    os << tokenTypeToString(token.type);
    if (!token.value.empty()) {
        os << "(" << token.value << ")";
    }

    os << " [" << token.line << ":" << token.column << "]";
    return os;
}

} // namespace elder

#endif