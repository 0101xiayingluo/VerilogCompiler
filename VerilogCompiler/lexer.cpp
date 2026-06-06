#include "lexer.h"
#include <cctype>
#include <iostream>

Lexer::Lexer(const std::string& source)
    : source(source), pos(0), line(1), column(1) {
}

char Lexer::peek() const {
    if (pos >= source.length()) return '\0';
    return source[pos];
}

char Lexer::getChar() {
    if (pos >= source.length()) return '\0';
    char c = source[pos++];
    if (c == '\n') {
        line++;
        column = 1;
    }
    else {
        column++;
    }
    return c;
}

void Lexer::skipWhitespace() {
    while (pos < source.length() && std::isspace(source[pos])) {
        getChar();
    }
}

void Lexer::skipComment() {
    if (peek() == '/') {
        getChar();
        if (peek() == '/') {
            // Line comment
            while (pos < source.length() && peek() != '\n') {
                getChar();
            }
        }
        else if (peek() == '*') {
            // Block comment
            getChar();
            while (pos < source.length()) {
                if (peek() == '*' && pos + 1 < source.length() && source[pos + 1] == '/') {
                    getChar();
                    getChar();
                    break;
                }
                getChar();
            }
        }
    }
}

Token Lexer::readIdentifier() {
    int startLine = line;
    int startCol = column;
    std::string ident;
    while (pos < source.length() && (std::isalnum(peek()) || peek() == '_')) {
        ident += getChar();
    }

    auto it = keywords.find(ident);
    if (it != keywords.end()) {
        return Token(it->second, ident, startLine, startCol);
    }
    return Token(TokenType::ID, ident, startLine, startCol);
}

Token Lexer::readNumber() {
    int startLine = line;
    int startCol = column;
    std::string num;
    while (pos < source.length() && (std::isdigit(peek()) || peek() == '\'' ||
        (peek() >= 'a' && peek() <= 'f') || (peek() >= 'A' && peek() <= 'F') ||
        peek() == 'b' || peek() == 'h' || peek() == 'd')) {
        num += getChar();
    }
    return Token(TokenType::NUMBER, num, startLine, startCol);
}

Token Lexer::readOperator() {
    int startLine = line;
    int startCol = column;
    char c = getChar();

    // Two-character operators
    if (c == '&' && peek() == '&') {
        getChar();
        return Token(TokenType::LAND, "&&", startLine, startCol);
    }
    if (c == '|' && peek() == '|') {
        getChar();
        return Token(TokenType::LOR, "||", startLine, startCol);
    }
    if (c == '=' && peek() == '=') {
        getChar();
        return Token(TokenType::EQ, "==", startLine, startCol);
    }
    if (c == '!' && peek() == '=') {
        getChar();
        return Token(TokenType::NE, "!=", startLine, startCol);
    }
    if (c == '>' && peek() == '=') {
        getChar();
        return Token(TokenType::GE, ">=", startLine, startCol);
    }
    if (c == '<' && peek() == '=') {
        getChar();
        return Token(TokenType::LE, "<=", startLine, startCol);
    }

    // Single-character operators
    switch (c) {
    case '=': return Token(TokenType::ASSIGN_OP, "=", startLine, startCol);
    case '&': return Token(TokenType::AND, "&", startLine, startCol);
    case '|': return Token(TokenType::OR, "|", startLine, startCol);
    case '^': return Token(TokenType::XOR, "^", startLine, startCol);
    case '+': return Token(TokenType::PLUS, "+", startLine, startCol);
    case '-': return Token(TokenType::MINUS, "-", startLine, startCol);
    case '*': return Token(TokenType::MUL, "*", startLine, startCol);
    case '/': return Token(TokenType::DIV, "/", startLine, startCol);
    case '!': return Token(TokenType::NOT, "!", startLine, startCol);
    case '~': return Token(TokenType::BITNOT, "~", startLine, startCol);
    case ';': return Token(TokenType::SEMICOLON, ";", startLine, startCol);
    case ',': return Token(TokenType::COMMA, ",", startLine, startCol);
    case '(': return Token(TokenType::LPAREN, "(", startLine, startCol);
    case ')': return Token(TokenType::RPAREN, ")", startLine, startCol);
    case '>': return Token(TokenType::GT, ">", startLine, startCol);
    case '<': return Token(TokenType::LT, "<", startLine, startCol);
    default:
        throw std::runtime_error("Unknown operator: " + std::string(1, c));
    }
}

Token Lexer::getNextToken() {
    skipWhitespace();

    if (pos >= source.length()) {
        return Token(TokenType::END_TOKEN, "", line, column);
    }

    // Check for comments
    if (peek() == '/') {
        skipComment();
        return getNextToken();
    }

    char c = peek();
    if (std::isalpha(c) || c == '_') {
        return readIdentifier();
    }
    if (std::isdigit(c)) {
        return readNumber();
    }

    return readOperator();
}

void Lexer::printTokens() {
    Token token = getNextToken();
    while (token.type != TokenType::END_TOKEN) {
        std::cout << "Line " << token.line << ", Col " << token.column << ": ";
        switch (token.type) {
        case TokenType::MODULE: std::cout << "MODULE"; break;
        case TokenType::INPUT: std::cout << "INPUT"; break;
        case TokenType::OUTPUT: std::cout << "OUTPUT"; break;
        case TokenType::WIRE: std::cout << "WIRE"; break;
        case TokenType::ASSIGN: std::cout << "ASSIGN"; break;
        case TokenType::ID: std::cout << "ID(" << token.value << ")"; break;
        case TokenType::NUMBER: std::cout << "NUMBER(" << token.value << ")"; break;
        case TokenType::ASSIGN_OP: std::cout << "="; break;
        case TokenType::AND: std::cout << "&"; break;
        case TokenType::OR: std::cout << "|"; break;
        case TokenType::PLUS: std::cout << "+"; break;
        case TokenType::SEMICOLON: std::cout << ";"; break;
        default: std::cout << "OTHER"; break;
        }
        std::cout << std::endl;
        token = getNextToken();
    }
}