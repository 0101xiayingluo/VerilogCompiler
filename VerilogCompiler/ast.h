#pragma once
#include <string>
#include <vector>
#include <memory>

// Base class
class ASTNode {
public:
    virtual ~ASTNode() = default;
};

// Port node
class PortNode : public ASTNode {
public:
    enum Direction { INPUT, OUTPUT };

    std::string name;
    Direction direction;

    PortNode(const std::string& n, Direction d) : name(n), direction(d) {}
};

// Wire node
class WireNode : public ASTNode {
public:
    std::string name;
    WireNode(const std::string& n) : name(n) {}
};

// Expression nodes
class ExprNode : public ASTNode {
public:
    virtual ~ExprNode() = default;
};

class VarNode : public ExprNode {
public:
    std::string name;
    VarNode(const std::string& n) : name(n) {}
};

class NumberNode : public ExprNode {
public:
    std::string value;
    NumberNode(const std::string& v) : value(v) {}
};

class BinaryOpNode : public ExprNode {
public:
    std::unique_ptr<ExprNode> left;
    std::string op;
    std::unique_ptr<ExprNode> right;

    BinaryOpNode(std::unique_ptr<ExprNode> l, const std::string& o, std::unique_ptr<ExprNode> r)
        : left(std::move(l)), op(o), right(std::move(r)) {
    }
};

class UnaryOpNode : public ExprNode {
public:
    std::string op;
    std::unique_ptr<ExprNode> expr;

    UnaryOpNode(const std::string& o, std::unique_ptr<ExprNode> e)
        : op(o), expr(std::move(e)) {
    }
};

// Assign node
class AssignNode : public ASTNode {
public:
    std::string lhs;
    std::unique_ptr<ExprNode> rhs;

    AssignNode(const std::string& l, std::unique_ptr<ExprNode> r)
        : lhs(l), rhs(std::move(r)) {
    }
};

// Module node
class ModuleNode : public ASTNode {
public:
    std::string name;
    std::vector<PortNode> ports;
    std::vector<WireNode> wires;
    std::vector<std::unique_ptr<AssignNode>> assigns;

    ModuleNode(const std::string& n) : name(n) {}

    void addPort(const std::string& name, PortNode::Direction dir);
    void addWire(const std::string& name);
    void addAssign(const std::string& lhs, std::unique_ptr<ExprNode> rhs);
};