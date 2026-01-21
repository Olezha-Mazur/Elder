#include "lexer.h"
#include <cctype>
#include <stdexcept>


namespace elder {

const std::unordered_map<std::string, TokenType> Lexer::keywords_ = {
    {"spell", TokenType::SPELL}, {"smn", TokenType::SMN},
    {"cast", TokenType::CAST},   {"if", TokenType::IF},
    {"else", TokenType::ELSE},   {"while", TokenType::WHILE},
    {"for", TokenType::FOR},     {"print", TokenType::PRINT},
    {"int", TokenType::INT},     {"bool", TokenType::BOOL}};
Lexer::Lexer(const std::string& source)
    : source_(source), current_(0), line_(1), column_(1) {
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    while (!isAtEnd()) {
        skipWhitespace();
        if (isAtEnd())
            break;
        Token token = scanToken();
        if (token.type == TokenType::INVALID) {
            throw std::runtime_error("Ошибка лексического анализа в строке " +
                                     std::to_string(token.line) + ", колонка " +
                                     std::to_string(token.column) + ": " +
                                     token.value);
        }

        tokens.push_back(token);
    }

    tokens.push_back(Token(TokenType::END_OF_FILE, line_, column_));
    return tokens;
}

Token Lexer::nextToken() {
    skipWhitespace();
    if (isAtEnd()) {
        return makeToken(TokenType::END_OF_FILE);
    }
    return scanToken();
}

Token Lexer::peek() {
    size_t savedCurrent = current_;
    size_t savedLine = line_;
    size_t savedColumn = column_;
    Token token = nextToken();
    current_ = savedCurrent;
    line_ = savedLine;
    column_ = savedColumn;
    return token;
}

bool Lexer::isAtEnd() const {
    return current_ >= source_.length();
}

char Lexer::advance() {
    if (isAtEnd())
        return '\0';
    char c = source_[current_++];
    column_++;
    return c;
}

char Lexer::peekChar() const {
    if (isAtEnd())
        return '\0';
    return source_[current_];
}

char Lexer::peekNextChar() const {
    if (current_ + 1 >= source_.length())
        return '\0';
    return source_[current_ + 1];
}

bool Lexer::match(char expected) {
    if (isAtEnd())
        return false;
    if (source_[current_] != expected)
        return false;
    advance();
    return true;
}

void Lexer::skipWhitespace() {
    while (!isAtEnd()) {
        char c = peekChar();
        switch (c) {
        case ' ':
        case '\t':
        case '\r':
            advance();
            break;
        case '\n':
            advance();
            line_++;
            column_ = 1;
            break;
        case '/':
            if (peekNextChar() == '/') {
                skipComment();
            } else {
                return;
            }
            break;
        default:
            return;
        }
    }
}

void Lexer::skipComment() {
    advance();
    advance();
    while (!isAtEnd() && peekChar() != '\n') {
        advance();
    }
}

Token Lexer::scanToken() {
    char c = peekChar();
    if (isAlpha(c)) {
        return scanIdentifier();
    }
    if (isDigit(c)) {
        return scanNumber();
    }
    return scanOperator();
}

Token Lexer::scanIdentifier() {
    size_t start = current_;
    int startColumn = column_;
    if (!isAlpha(peekChar())) {
        return errorToken("Идентификатор должен начинаться с буквы");
    }
    while (isAlphaNumeric(peekChar())) {
        advance();
    }

    std::string text = source_.substr(start, current_ - start);
    auto it = keywords_.find(text);
    if (it != keywords_.end()) {
        return Token(it->second, text, line_, startColumn);
    }
    return Token(TokenType::IDENTIFIER, text, line_, startColumn);
}

Token Lexer::scanNumber() {
    size_t start = current_;
    int startColumn = column_;
    while (isDigit(peekChar())) {
        advance();
    }

    std::string number = source_.substr(start, current_ - start);
    return Token(TokenType::NUMBER, number, line_, startColumn);
}

Token Lexer::scanOperator() {
    int startColumn = column_;
    char c = advance();
    switch (c) {
    case '(':
        return makeToken(TokenType::LPAREN);
    case ')':
        return makeToken(TokenType::RPAREN);
    case '{':
        return makeToken(TokenType::LBRACE);
    case '}':
        return makeToken(TokenType::RBRACE);
    case '[':
        return makeToken(TokenType::LBRACKET);
    case ']':
        return makeToken(TokenType::RBRACKET);
    case ',':
        return makeToken(TokenType::COMMA);
    case ':':
        return makeToken(TokenType::COLON);
    case '+':
        return makeToken(TokenType::PLUS);
    case '*':
        return makeToken(TokenType::STAR);
    case '%':
        return makeToken(TokenType::PERCENT);
    case '=':
        if (match('=')) {
            return Token(TokenType::EQ, "==", line_, startColumn);
        } else if (match('>')) {
            return Token(TokenType::ARROW_EQ, "=>", line_, startColumn);
        }
        return makeToken(TokenType::ASSIGN);
    case '!':
        if (match('=')) {
            return Token(TokenType::NE, "!=", line_, startColumn);
        }
        return makeToken(TokenType::NOT);
    case '<':
        if (match('=')) {
            return Token(TokenType::LE, "<=", line_, startColumn);
        }
        return makeToken(TokenType::LT);
    case '>':
        if (match('=')) {
            return Token(TokenType::GE, ">=", line_, startColumn);
        }
        return makeToken(TokenType::GT);
    case '&':
        if (match('&')) {
            return Token(TokenType::AND, "&&", line_, startColumn);
        }
        return errorToken("Неожиданный символ '&'");
    case '|':
        if (match('|')) {
            return Token(TokenType::OR, "||", line_, startColumn);
        }
        return errorToken("Неожиданный символ '|'");
    case '-':
        if (match('>')) {
            return Token(TokenType::ARROW, "->", line_, startColumn);
        }
        if (isDigit(peekChar())) {
            while (isDigit(peekChar())) {
                advance();
            }

            std::string number =
                source_.substr(startColumn - 1 + (current_ - startColumn),
                               current_ - (startColumn - 1));
            return Token(
                TokenType::NUMBER,
                "-" + source_.substr(startColumn, current_ - startColumn),
                line_, startColumn);
        }

        return makeToken(TokenType::MINUS);
    case '/':
        return makeToken(TokenType::SLASH);
    default:
        return errorToken("Неизвестный символ '" + std::string(1, c) + "'");
    }
}

bool Lexer::isDigit(char c) const {
    return c >= '0' && c <= '9';
}

bool Lexer::isAlpha(char c) const {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

bool Lexer::isAlphaNumeric(char c) const {
    return isAlpha(c) || isDigit(c) || c == '_';
}

Token Lexer::makeToken(TokenType type) const {
    return Token(type, line_, column_ - 1);
}

Token Lexer::makeToken(TokenType type, const std::string& value) const {
    return Token(type, value, line_,
                 column_ - static_cast<int>(value.length()));
}

Token Lexer::errorToken(const std::string& message) const {
    return Token(TokenType::INVALID, message, line_, column_);
}

} // namespace elder
