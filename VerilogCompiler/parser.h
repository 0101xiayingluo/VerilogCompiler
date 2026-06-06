#pragma once
#include "lexer.h"
#include "ast.h"
#include <memory>
#include <vector>
#include <unordered_map>

class Parser {
public:
    Parser(const std::string& source);
    std::unique_ptr<ModuleNode> parse();

private:
    Lexer lexer;
    Token currentToken;

    void advance();
    void expect(TokenType type, const std::string& errorMsg);

    std::unique_ptr<ModuleNode> parseModule();
    void parsePortList(std::vector<PortNode>& ports, PortNode::Direction dir);
    void parseWireList(std::vector<WireNode>& wires);
    std::unique_ptr<AssignNode> parseAssign();

    // Expression parsing
    std::unique_ptr<ExprNode> parseExpression();
    std::unique_ptr<ExprNode> parseOrExpr();
    std::unique_ptr<ExprNode> parseAndExpr();
    std::unique_ptr<ExprNode> parseBitOrExpr();
    std::unique_ptr<ExprNode> parseBitXorExpr();
    std::unique_ptr<ExprNode> parseBitAndExpr();
    std::unique_ptr<ExprNode> parseEqualityExpr();
    std::unique_ptr<ExprNode> parseRelationalExpr();
    std::unique_ptr<ExprNode> parseAddExpr();
    std::unique_ptr<ExprNode> parseMulExpr();
    std::unique_ptr<ExprNode> parseUnaryExpr();
    std::unique_ptr<ExprNode> parsePrimaryExpr();
};