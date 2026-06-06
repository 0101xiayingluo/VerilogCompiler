#include "parser.h"
#include <stdexcept>
#include <iostream>

Parser::Parser(const std::string& source) : lexer(source) {
    advance();
}

void Parser::advance() {
    currentToken = lexer.getNextToken();
}

void Parser::expect(TokenType type, const std::string& errorMsg) {
    if (currentToken.type != type) {
        throw std::runtime_error(errorMsg + " at line " +
            std::to_string(currentToken.line) + ", column " +
            std::to_string(currentToken.column));
    }
    advance();
}

std::unique_ptr<ModuleNode> Parser::parse() {
    return parseModule();
}

std::unique_ptr<ModuleNode> Parser::parseModule() {
    expect(TokenType::MODULE, "Expected 'module'");

    std::string moduleName = currentToken.value;
    expect(TokenType::ID, "Expected module name");

    expect(TokenType::LPAREN, "Expected '(' after module name");

    auto module = std::make_unique<ModuleNode>(moduleName);

    // 解析端口名称列表（只是名称，没有方向）
    std::vector<std::string> portNames;

    // 第一个端口名
    if (currentToken.type == TokenType::ID) {
        portNames.push_back(currentToken.value);
        advance();

        // 后续端口名
        while (currentToken.type == TokenType::COMMA) {
            advance();
            if (currentToken.type == TokenType::ID) {
                portNames.push_back(currentToken.value);
                advance();
            }
            else {
                break;
            }
        }
    }

    expect(TokenType::RPAREN, "Expected ')' after ports");
    expect(TokenType::SEMICOLON, "Expected ';' after port list");

    // 先存储端口名称，稍后根据 input/output 声明确定方向
    std::unordered_map<std::string, PortNode::Direction> portDirections;

    // 解析 input/output/wire/assign 声明
    while (currentToken.type != TokenType::END_TOKEN) {
        if (currentToken.type == TokenType::INPUT) {
            advance(); // 跳过 input

            std::vector<std::string> names;
            names.push_back(currentToken.value);
            expect(TokenType::ID, "Expected port name");

            while (currentToken.type == TokenType::COMMA) {
                advance();
                names.push_back(currentToken.value);
                expect(TokenType::ID, "Expected port name");
            }

            for (const auto& name : names) {
                portDirections[name] = PortNode::INPUT;
            }

            expect(TokenType::SEMICOLON, "Expected ';' after input list");
        }
        else if (currentToken.type == TokenType::OUTPUT) {
            advance(); // 跳过 output

            std::vector<std::string> names;
            names.push_back(currentToken.value);
            expect(TokenType::ID, "Expected port name");

            while (currentToken.type == TokenType::COMMA) {
                advance();
                names.push_back(currentToken.value);
                expect(TokenType::ID, "Expected port name");
            }

            for (const auto& name : names) {
                portDirections[name] = PortNode::OUTPUT;
            }

            expect(TokenType::SEMICOLON, "Expected ';' after output list");
        }
        else if (currentToken.type == TokenType::WIRE) {
            advance(); // 跳过 wire

            std::vector<std::string> names;
            names.push_back(currentToken.value);
            expect(TokenType::ID, "Expected wire name");

            while (currentToken.type == TokenType::COMMA) {
                advance();
                names.push_back(currentToken.value);
                expect(TokenType::ID, "Expected wire name");
            }

            for (const auto& name : names) {
                module->wires.emplace_back(name);
            }

            expect(TokenType::SEMICOLON, "Expected ';' after wire list");
        }
        else if (currentToken.type == TokenType::ASSIGN) {
            module->assigns.push_back(parseAssign());
        }
        else if (currentToken.type == TokenType::MODULE) {
            // 遇到 module 关键字，应该是 endmodule
            // 检查是不是 endmodule
            if (currentToken.value == "endmodule") {
                advance(); // 跳过 endmodule
                break;
            }
        }
        else {
            // 未知 token，但可能是 endmodule
            if (currentToken.type == TokenType::ID && currentToken.value == "endmodule") {
                advance();
                break;
            }
            // 否则报错
            throw std::runtime_error("Unexpected token: " + currentToken.value);
        }
    }

    // 根据收集的方向信息创建端口
    for (const auto& portName : portNames) {
        auto it = portDirections.find(portName);
        if (it != portDirections.end()) {
            module->ports.emplace_back(portName, it->second);
        }
        else {
            // 如果没有声明方向，默认为 input
            module->ports.emplace_back(portName, PortNode::INPUT);
        }
    }

    // 可选：跳过模块名（如果存在）
    if (currentToken.type == TokenType::ID) {
        advance();
    }

    return module;
}

void Parser::parsePortList(std::vector<PortNode>& ports, PortNode::Direction dir) {
    // 这个函数现在可能不需要了，保留但简化
    advance(); // Skip input/output

    ports.emplace_back(currentToken.value, dir);
    expect(TokenType::ID, "Expected port name");

    while (currentToken.type == TokenType::COMMA) {
        advance();
        ports.emplace_back(currentToken.value, dir);
        expect(TokenType::ID, "Expected port name");
    }

    expect(TokenType::SEMICOLON, "Expected ';' after port list");
}

void Parser::parseWireList(std::vector<WireNode>& wires) {
    // 这个函数现在可能不需要了，保留但简化
    advance(); // Skip wire

    wires.emplace_back(currentToken.value);
    expect(TokenType::ID, "Expected wire name");

    while (currentToken.type == TokenType::COMMA) {
        advance();
        wires.emplace_back(currentToken.value);
        expect(TokenType::ID, "Expected wire name");
    }

    expect(TokenType::SEMICOLON, "Expected ';' after wire list");
}

std::unique_ptr<AssignNode> Parser::parseAssign() {
    advance(); // Skip assign

    std::string lhs = currentToken.value;
    expect(TokenType::ID, "Expected left-hand side variable");

    expect(TokenType::ASSIGN_OP, "Expected '='");

    auto rhs = parseExpression();

    expect(TokenType::SEMICOLON, "Expected ';' after assign");

    return std::make_unique<AssignNode>(lhs, std::move(rhs));
}

// Expression parsing with precedence
std::unique_ptr<ExprNode> Parser::parseExpression() {
    return parseOrExpr();
}

std::unique_ptr<ExprNode> Parser::parseOrExpr() {
    auto left = parseAndExpr();

    while (currentToken.type == TokenType::LOR) {
        std::string op = currentToken.value;
        advance();
        auto right = parseAndExpr();
        left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
    }

    return left;
}

std::unique_ptr<ExprNode> Parser::parseAndExpr() {
    auto left = parseBitOrExpr();

    while (currentToken.type == TokenType::LAND) {
        std::string op = currentToken.value;
        advance();
        auto right = parseBitOrExpr();
        left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
    }

    return left;
}

std::unique_ptr<ExprNode> Parser::parseBitOrExpr() {
    auto left = parseBitXorExpr();

    while (currentToken.type == TokenType::OR) {
        std::string op = currentToken.value;
        advance();
        auto right = parseBitXorExpr();
        left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
    }

    return left; 
}

std::unique_ptr<ExprNode> Parser::parseBitXorExpr() {
    auto left = parseBitAndExpr();

    while (currentToken.type == TokenType::XOR) {
        std::string op = currentToken.value;
        advance();
        auto right = parseBitAndExpr();
        left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
    }

    return left;
}

std::unique_ptr<ExprNode> Parser::parseBitAndExpr() {
    auto left = parseEqualityExpr();

    while (currentToken.type == TokenType::AND) {
        std::string op = currentToken.value;
        advance();
        auto right = parseEqualityExpr();
        left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
    }

    return left;
}

std::unique_ptr<ExprNode> Parser::parseEqualityExpr() {
    auto left = parseRelationalExpr();

    while (currentToken.type == TokenType::EQ || currentToken.type == TokenType::NE) {
        std::string op = currentToken.value;
        advance();
        auto right = parseRelationalExpr();
        left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
    }

    return left;
}

std::unique_ptr<ExprNode> Parser::parseRelationalExpr() {
    auto left = parseAddExpr();

    while (currentToken.type == TokenType::GT || currentToken.type == TokenType::LT ||
        currentToken.type == TokenType::GE || currentToken.type == TokenType::LE) {
        std::string op = currentToken.value;
        advance();
        auto right = parseAddExpr();
        left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
    }

    return left;
}

std::unique_ptr<ExprNode> Parser::parseAddExpr() {
    auto left = parseMulExpr();

    while (currentToken.type == TokenType::PLUS || currentToken.type == TokenType::MINUS) {
        std::string op = currentToken.value;
        advance();
        auto right = parseMulExpr();
        left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
    }

    return left;
}

std::unique_ptr<ExprNode> Parser::parseMulExpr() {
    auto left = parseUnaryExpr();

    while (currentToken.type == TokenType::MUL || currentToken.type == TokenType::DIV) {
        std::string op = currentToken.value;
        advance();
        auto right = parseUnaryExpr();
        left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
    }

    return left;
}

std::unique_ptr<ExprNode> Parser::parseUnaryExpr() {
    if (currentToken.type == TokenType::NOT || currentToken.type == TokenType::BITNOT ||
        currentToken.type == TokenType::PLUS || currentToken.type == TokenType::MINUS) {
        std::string op = currentToken.value;
        advance();
        auto expr = parseUnaryExpr();
        return std::make_unique<UnaryOpNode>(op, std::move(expr));
    }

    return parsePrimaryExpr();
}

std::unique_ptr<ExprNode> Parser::parsePrimaryExpr() {
    if (currentToken.type == TokenType::ID) {
        std::string name = currentToken.value;
        advance();
        return std::make_unique<VarNode>(name);
    }
    else if (currentToken.type == TokenType::NUMBER) {
        std::string num = currentToken.value;
        advance();
        return std::make_unique<NumberNode>(num);
    }
    else if (currentToken.type == TokenType::LPAREN) {
        advance();
        auto expr = parseExpression();
        expect(TokenType::RPAREN, "Expected ')'");
        return expr;
    }

    throw std::runtime_error("Unexpected token in primary expression: " + currentToken.value);
}