#ifndef LEXER_H
#define LEXER_H
#include "token.h"
#include <string>
#include <unordered_map>
#include <vector>


namespace elder {


class Lexer {
  public:

    explicit Lexer(const std::string& source);
    std::vector<Token> tokenize();
    Token nextToken();
    Token peek();
    bool isAtEnd() const;

  private:

    std::string source_;
    size_t current_;
    size_t line_;
    size_t column_;
    static const std::unordered_map<std::string, TokenType> keywords_;
    char advance();
    char peekChar() const;
    char peekNextChar() const;
    bool match(char expected);
    void skipWhitespace();
    void skipComment();
    Token scanToken();
    Token scanIdentifier();
    Token scanNumber();
    Token scanOperator();
    bool isDigit(char c) const;
    bool isAlpha(char c) const;
    bool isAlphaNumeric(char c) const;
    Token makeToken(TokenType type) const;
    Token makeToken(TokenType type, const std::string& value) const;
    Token errorToken(const std::string& message) const;
};
} // namespace elder

#endif