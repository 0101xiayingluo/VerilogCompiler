#pragma once
#include <string>
#include <vector>
#include <map>
#include <memory>
#include "ast.h"

enum class IROp {
    ADD, SUB, MUL, DIV,
    AND, OR, XOR, LAND, LOR, NOT,
    BITNOT,
    EQ, NE, GT, LT, GE, LE,
    ASSIGN
};

class IROperand {
public:
    enum class Type {
        VAR,
        CONST,
        LABEL
    };

    Type type;
    std::string value;

    IROperand() : type(Type::VAR), value("") {}
    IROperand(Type t, const std::string& v) : type(t), value(v) {}
};

class IRInstruction {
public:
    IROp op;
    std::unique_ptr<IROperand> dest;
    std::unique_ptr<IROperand> src1;
    std::unique_ptr<IROperand> src2;

    IRInstruction(IROp o, std::unique_ptr<IROperand> d,
        std::unique_ptr<IROperand> s1,
        std::unique_ptr<IROperand> s2 = nullptr)
        : op(o), dest(std::move(d)), src1(std::move(s1)), src2(std::move(s2)) {
    }
};

class BasicBlock {
public:
    std::string name;
    std::vector<IRInstruction> instrs;
    std::vector<BasicBlock*> succs;
    std::vector<BasicBlock*> preds;

    BasicBlock(const std::string& n) : name(n) {}
};

enum class VarType {
    INPUT,
    OUTPUT,
    WIRE
};

class IRModule {
public:
    std::string name;
    std::vector<BasicBlock*> blocks;
    BasicBlock* entry;
    std::map<std::string, IROperand> vars;
    std::map<std::string, VarType> varTypes;

    IRModule(const std::string& n) : name(n), entry(nullptr) {}
    ~IRModule();

    void addVar(const std::string& name, VarType type) {
        vars[name] = IROperand(IROperand::Type::VAR, name);
        varTypes[name] = type;
    }

    bool isInput(const std::string& name) const {
        auto it = varTypes.find(name);
        return it != varTypes.end() && it->second == VarType::INPUT;
    }

    bool isOutput(const std::string& name) const {
        auto it = varTypes.find(name);
        return it != varTypes.end() && it->second == VarType::OUTPUT;
    }

    bool isWire(const std::string& name) const {
        auto it = varTypes.find(name);
        return it != varTypes.end() && it->second == VarType::WIRE;
    }
};

class IRGenerator {
public:
    IRGenerator();
    std::unique_ptr<IRModule> generate(ModuleNode* module);

private:
    int tempVarCounter;

    std::string newTempVar();
    std::unique_ptr<IROperand> generateExpression(ExprNode* expr, BasicBlock* block);
    void generateAssign(AssignNode* assign, BasicBlock* block);
};