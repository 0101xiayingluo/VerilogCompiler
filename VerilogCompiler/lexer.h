#pragma once
#include <string>
#include <vector>
#include <unordered_map>

enum class TokenType {
    // Keywords
    MODULE, INPUT, OUTPUT, WIRE, ASSIGN,
    // Identifiers and numbers
    ID, NUMBER,
    // Symbols
    SEMICOLON, COMMA, LPAREN, RPAREN,
    // Operators
    ASSIGN_OP, AND, OR, XOR, PLUS, MINUS, MUL, DIV,
    NOT, BITNOT, LAND, LOR, GT, LT, GE, LE, EQ, NE,
    // End of file
    END_TOKEN  // ���������ͻ
};

struct Token {
    TokenType type;
    std::string value;
    int line;
    int column;

    // Ĭ�Ϲ��캯��
    Token() : type(TokenType::END_TOKEN), value(""), line(0), column(0) {}

    Token(TokenType t, const std::string& v, int l, int c)
        : type(t), value(v), line(l), column(c) {
    }
};

class Lexer {
public:
    Lexer(const std::string& source);
    Token getNextToken();
    void printTokens();

private:
    std::string source;
    size_t pos;
    int line;
    int column;

    char peek() const;
    char getChar();
    void skipWhitespace();
    void skipComment();
    Token readIdentifier();
    Token readNumber();
    Token readOperator();

    std::unordered_map<std::string, TokenType> keywords = {
        {"module", TokenType::MODULE},
        {"endmodule", TokenType::MODULE},
        {"input", TokenType::INPUT},
        {"output", TokenType::OUTPUT},
        {"wire", TokenType::WIRE},
        {"assign", TokenType::ASSIGN}
    };
};