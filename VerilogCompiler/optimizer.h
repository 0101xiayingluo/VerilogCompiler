#pragma once
#include "ir.h"
#include <unordered_set>

class IROptimizer {
public:
    IROptimizer() = default;

    void optimize(IRModule* module);

private:
    void constantFolding(IRModule* module);
    void constantPropagation(IRModule* module);
    void deadCodeElimination(IRModule* module);
    void redundantAssignmentElimination(IRModule* module);
    void commonSubexpressionElimination(IRModule* module);
    void algebraicSimplification(IRModule* module);

    bool isConstant(IROperand* operand);
    std::string evaluateConstant(IROp op, const std::string& val1, const std::string& val2);
    std::string getExprSignature(IRInstruction* instr);
};