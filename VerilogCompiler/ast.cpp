#include "ast.h"

void ModuleNode::addPort(const std::string& name, PortNode::Direction dir) {
    ports.emplace_back(name, dir);
}

void ModuleNode::addWire(const std::string& name) {
    wires.emplace_back(name);
}

void ModuleNode::addAssign(const std::string& lhs, std::unique_ptr<ExprNode> rhs) {
    assigns.push_back(std::make_unique<AssignNode>(lhs, std::move(rhs)));
}