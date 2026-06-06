#include "ir.h"
#include "ast.h"
#include <sstream>

IRModule::~IRModule() {
    for (auto block : blocks) {
        delete block;
    }
}

IRGenerator::IRGenerator() : tempVarCounter(0) {}

std::string IRGenerator::newTempVar() {
    return "t" + std::to_string(tempVarCounter++);
}

std::unique_ptr<IROperand> IRGenerator::generateExpression(ExprNode* expr, BasicBlock* block) {
    if (auto var = dynamic_cast<VarNode*>(expr)) {
        return std::make_unique<IROperand>(IROperand::Type::VAR, var->name);
    }
    else if (auto num = dynamic_cast<NumberNode*>(expr)) {
        return std::make_unique<IROperand>(IROperand::Type::CONST, num->value);
    }
    else if (auto binOp = dynamic_cast<BinaryOpNode*>(expr)) {
        auto left = generateExpression(binOp->left.get(), block);
        auto right = generateExpression(binOp->right.get(), block);

        IROp op;
        if (binOp->op == "+") op = IROp::ADD;
        else if (binOp->op == "-") op = IROp::SUB;
        else if (binOp->op == "*") op = IROp::MUL;
        else if (binOp->op == "/") op = IROp::DIV;
        else if (binOp->op == "&") op = IROp::AND;
        else if (binOp->op == "|") op = IROp::OR;
        else if (binOp->op == "^") op = IROp::XOR;
        else if (binOp->op == "&&") op = IROp::LAND;
        else if (binOp->op == "||") op = IROp::LOR;
        else if (binOp->op == "==") op = IROp::EQ;
        else if (binOp->op == "!=") op = IROp::NE;
        else if (binOp->op == ">") op = IROp::GT;
        else if (binOp->op == "<") op = IROp::LT;
        else if (binOp->op == ">=") op = IROp::GE;
        else if (binOp->op == "<=") op = IROp::LE;
        else throw std::runtime_error("Unknown binary operator: " + binOp->op);

        std::string tempVar = newTempVar();
        auto dest = std::make_unique<IROperand>(IROperand::Type::VAR, tempVar);

        block->instrs.emplace_back(op, std::move(dest), std::move(left), std::move(right));

        return std::make_unique<IROperand>(IROperand::Type::VAR, tempVar);
    }
    else if (auto unaryOp = dynamic_cast<UnaryOpNode*>(expr)) {
        auto operand = generateExpression(unaryOp->expr.get(), block);

        IROp op;
        if (unaryOp->op == "!") op = IROp::NOT;
        else if (unaryOp->op == "~") op = IROp::BITNOT;
        else throw std::runtime_error("Unknown unary operator: " + unaryOp->op);

        std::string tempVar = newTempVar();
        auto dest = std::make_unique<IROperand>(IROperand::Type::VAR, tempVar);

        block->instrs.emplace_back(op, std::move(dest), std::move(operand));

        return std::make_unique<IROperand>(IROperand::Type::VAR, tempVar);
    }

    throw std::runtime_error("Unknown expression type");
}

void IRGenerator::generateAssign(AssignNode* assign, BasicBlock* block) {
    auto rhs = generateExpression(assign->rhs.get(), block);

    auto dest = std::make_unique<IROperand>(IROperand::Type::VAR, assign->lhs);
    block->instrs.emplace_back(IROp::ASSIGN, std::move(dest), std::move(rhs));
}

std::unique_ptr<IRModule> IRGenerator::generate(ModuleNode* module) {
    auto irModule = std::make_unique<IRModule>(module->name);

    auto mainBlock = new BasicBlock("BB1");
    irModule->blocks.push_back(mainBlock);
    irModule->entry = mainBlock;

    for (const auto& port : module->ports) {
        if (port.direction == PortNode::INPUT) {
            irModule->addVar(port.name, VarType::INPUT);
        }
        else if (port.direction == PortNode::OUTPUT) {
            irModule->addVar(port.name, VarType::OUTPUT);
        }
    }

    for (const auto& wire : module->wires) {
        irModule->addVar(wire.name, VarType::WIRE);
    }

    for (const auto& assign : module->assigns) {
        generateAssign(assign.get(), mainBlock);
    }

    return irModule;
}
