#include "dot_generator.h"
#include <iostream>

DotGenerator::DotGenerator() : nodeCounter(0) {}

std::string DotGenerator::generate(ModuleNode* module) {
    return generateModule(module);
}

std::string DotGenerator::generateModule(ModuleNode* module) {
    std::stringstream ss;
    std::stringstream edges;

    ss << "digraph \"" << module->name << "\" {\n";
    ss << "  label=\"" << module->name << "\";\n";
    ss << "  rankdir=LR;\n";
    ss << "  remincross=true;\n\n";

    // 添加所有输入端口
    for (const auto& port : module->ports) {
        if (port.direction == PortNode::INPUT) {
            std::string nodeId = getNodeId(port.name);
            ss << "  " << nodeId << " [ shape=octagon, label=\"" << port.name
                << "\", color=\"black\", fontcolor=\"black\"];\n";
        }
    }

    // 添加所有输出端口
    for (const auto& port : module->ports) {
        if (port.direction == PortNode::OUTPUT) {
            std::string nodeId = getNodeId(port.name);
            ss << "  " << nodeId << " [ shape=octagon, label=\"" << port.name
                << "\", color=\"black\", fontcolor=\"black\"];\n";
        }
    }

    // 添加内部 wires
    for (const auto& wire : module->wires) {
        std::string nodeId = getNodeId(wire.name);
        ss << "  " << nodeId << " [ shape=diamond, label=\"" << wire.name
            << "\", color=\"black\", fontcolor=\"black\"];\n";
    }

    // 处理每个 assign 语句，生成门电路节点和连接
    for (const auto& assign : module->assigns) {
        std::string lhsId = getNodeId(assign->lhs);

        // 生成表达式，返回结果节点 ID
        std::string resultId = generateExpression(assign->rhs.get(), edges);

        // 连接结果到左值
        edges << "  " << resultId << " -> " << lhsId << " [color=\"black\", fontcolor=\"black\"];\n";
    }

    ss << edges.str();
    ss << "}\n";

    return ss.str();
}

std::string DotGenerator::generateExpression(ExprNode* expr, std::stringstream& edges) {
    if (auto var = dynamic_cast<VarNode*>(expr)) {
        return getNodeId(var->name);
    }
    else if (auto num = dynamic_cast<NumberNode*>(expr)) {
        // 常量节点
        std::string nodeId = newTempNode();
        edges << "  " << nodeId << " [ shape=box, label=\"" << num->value
            << "\", color=\"blue\", fontcolor=\"blue\"];\n";
        return nodeId;
    }
    else if (auto binOp = dynamic_cast<BinaryOpNode*>(expr)) {
        // 生成左右子表达式
        std::string leftId = generateExpression(binOp->left.get(), edges);
        std::string rightId = generateExpression(binOp->right.get(), edges);

        // 创建操作符节点
        std::string opId = newTempNode();
        std::string opLabel = opToLabel(binOp->op);
        std::string opShape = opToShape(binOp->op);

        edges << "  " << opId << " [ shape=" << opShape << ", label=\"" << opLabel
            << "\", color=\"black\", fontcolor=\"black\"];\n";

        // 连接输入到操作符
        edges << "  " << leftId << " -> " << opId << " [color=\"black\", fontcolor=\"black\", label=\"\"];\n";
        edges << "  " << rightId << " -> " << opId << " [color=\"black\", fontcolor=\"black\", label=\"\"];\n";

        return opId;
    }
    else if (auto unaryOp = dynamic_cast<UnaryOpNode*>(expr)) {
        // 生成子表达式
        std::string exprId = generateExpression(unaryOp->expr.get(), edges);

        // 创建操作符节点
        std::string opId = newTempNode();
        std::string opLabel = opToLabel(unaryOp->op);

        edges << "  " << opId << " [ shape=box, label=\"" << opLabel
            << "\", color=\"black\", fontcolor=\"black\"];\n";

        // 连接输入到操作符
        edges << "  " << exprId << " -> " << opId << " [color=\"black\", fontcolor=\"black\", label=\"\"];\n";

        return opId;
    }

    throw std::runtime_error("Unknown expression type in dot generation");
}

std::string DotGenerator::getNodeId(const std::string& name) {
    if (nodeIds.find(name) == nodeIds.end()) {
        nodeIds[name] = "n" + std::to_string(nodeCounter++);
    }
    return nodeIds[name];
}

std::string DotGenerator::newTempNode() {
    return "c" + std::to_string(nodeCounter++);
}

std::string DotGenerator::opToLabel(const std::string& op) {
    if (op == "&") return "AND";
    if (op == "|") return "OR";
    if (op == "^") return "XOR";
    if (op == "+") return "ADD";
    if (op == "-") return "SUB";
    if (op == "*") return "MUL";
    if (op == "/") return "DIV";
    if (op == "&&") return "AND";
    if (op == "||") return "OR";
    if (op == "!") return "NOT";
    if (op == "~") return "BITNOT";
    if (op == "==") return "EQ";
    if (op == "!=") return "NE";
    if (op == ">") return "GT";
    if (op == "<") return "LT";
    if (op == ">=") return "GE";
    if (op == "<=") return "LE";
    return op;
}

std::string DotGenerator::opToShape(const std::string& op) {
    if (op == "&" || op == "|" || op == "^") return "box";
    if (op == "+" || op == "-" || op == "*" || op == "/") return "box";
    return "box";
}