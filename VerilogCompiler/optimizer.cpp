#include "optimizer.h"
#include <iostream>
#include <unordered_map>

void IROptimizer::optimize(IRModule* module) {
    constantFolding(module);
    constantPropagation(module);
    algebraicSimplification(module);
    redundantAssignmentElimination(module);
    commonSubexpressionElimination(module);
    deadCodeElimination(module);
}

bool IROptimizer::isConstant(IROperand* operand) {
    return operand && operand->type == IROperand::Type::CONST;
}

std::string IROptimizer::evaluateConstant(IROp op, const std::string& val1, const std::string& val2) {
    int v1 = std::stoi(val1);
    int v2 = std::stoi(val2);
    int result = 0;

    switch (op) {
        case IROp::ADD: result = v1 + v2; break;
        case IROp::SUB: result = v1 - v2; break;
        case IROp::MUL: result = v1 * v2; break;
        case IROp::DIV:
            if (v2 == 0) {
                std::cerr << "Warning: division by zero in constant folding" << std::endl;
                return "";
            }
            result = v1 / v2;
            break;
        case IROp::AND: result = v1 & v2; break;
        case IROp::OR: result = v1 | v2; break;
        case IROp::XOR: result = v1 ^ v2; break;
        case IROp::LAND: result = (v1 && v2) ? 1 : 0; break;
        case IROp::LOR: result = (v1 || v2) ? 1 : 0; break;
        case IROp::EQ: result = (v1 == v2) ? 1 : 0; break;
        case IROp::NE: result = (v1 != v2) ? 1 : 0; break;
        case IROp::GT: result = (v1 > v2) ? 1 : 0; break;
        case IROp::LT: result = (v1 < v2) ? 1 : 0; break;
        case IROp::GE: result = (v1 >= v2) ? 1 : 0; break;
        case IROp::LE: result = (v1 <= v2) ? 1 : 0; break;
        default: return "";
    }
    return std::to_string(result);
}

void IROptimizer::constantFolding(IRModule* module) {
    for (auto block : module->blocks) {
        for (auto& instr : block->instrs) {
            if (instr.op == IROp::ASSIGN) continue;

            bool hasSrc2 = (instr.op != IROp::NOT && instr.op != IROp::BITNOT);

            if (isConstant(instr.src1.get()) && (!hasSrc2 || isConstant(instr.src2.get()))) {
                std::string result;

                if (hasSrc2) {
                    result = evaluateConstant(instr.op,
                        instr.src1->value,
                        instr.src2->value);
                } else {
                    int v = std::stoi(instr.src1->value);
                    if (instr.op == IROp::NOT) result = std::to_string(v == 0 ? 1 : 0);
                    else if (instr.op == IROp::BITNOT) result = std::to_string(~v);
                }

                if (!result.empty()) {
                    instr.op = IROp::ASSIGN;
                    instr.src1 = std::make_unique<IROperand>(IROperand::Type::CONST, result);
                    instr.src2 = nullptr;
                }
            }
        }
    }
}

void IROptimizer::constantPropagation(IRModule* module) {
    bool changed;
    do {
        changed = false;
        
        std::unordered_map<std::string, std::string> constVars;
        
        for (auto block : module->blocks) {
            for (const auto& instr : block->instrs) {
                if (instr.op == IROp::ASSIGN && 
                    instr.src1 && instr.src1->type == IROperand::Type::CONST) {
                    // x = constant
                    constVars[instr.dest->value] = instr.src1->value;
                }
            }
        }
        
        if (constVars.empty()) {
            break;
        }
        
        for (auto block : module->blocks) {
            for (auto& instr : block->instrs) {
                if (instr.src1 && instr.src1->type == IROperand::Type::VAR) {
                    auto it = constVars.find(instr.src1->value);
                    if (it != constVars.end()) {
                        instr.src1 = std::make_unique<IROperand>(
                            IROperand::Type::CONST, it->second);
                        changed = true;
                    }
                }

                if (instr.src2 && instr.src2->type == IROperand::Type::VAR) {
                    auto it = constVars.find(instr.src2->value);
                    if (it != constVars.end()) {
                        instr.src2 = std::make_unique<IROperand>(
                            IROperand::Type::CONST, it->second);
                        changed = true;
                    }
                }
            }
        }
        
        if (changed) {
            constantFolding(module);
        }
        
    } while (changed);
}

void IROptimizer::algebraicSimplification(IRModule* module) {
    for (auto block : module->blocks) {
        for (auto& instr : block->instrs) {
            if (instr.op == IROp::ASSIGN) continue;

            bool hasSrc2 = (instr.op != IROp::NOT && instr.op != IROp::BITNOT);

            if (!hasSrc2) {
                continue;
            }

            std::string src1Val = instr.src1->value;
            std::string src2Val = instr.src2->value;

            if (instr.op == IROp::AND) {
                if (src1Val == src2Val) {
                    instr.op = IROp::ASSIGN;
                    instr.src1 = std::make_unique<IROperand>(IROperand::Type::VAR, src1Val);
                    instr.src2 = nullptr;
                }
                else if (src1Val == "0" || src2Val == "0") {
                    instr.op = IROp::ASSIGN;
                    instr.src1 = std::make_unique<IROperand>(IROperand::Type::CONST, "0");
                    instr.src2 = nullptr;
                }
                else if (src1Val == "1") {
                    // 1 & x -> x
                    instr.op = IROp::ASSIGN;
                    instr.src1 = std::make_unique<IROperand>(IROperand::Type::VAR, src2Val);
                    instr.src2 = nullptr;
                }
                else if (src2Val == "1") {
                    // x & 1 -> x
                    instr.op = IROp::ASSIGN;
                    instr.src1 = std::make_unique<IROperand>(IROperand::Type::VAR, src1Val);
                    instr.src2 = nullptr;
                }
            }
            else if (instr.op == IROp::OR) {
                if (src1Val == src2Val) {
                    instr.op = IROp::ASSIGN;
                    instr.src1 = std::make_unique<IROperand>(IROperand::Type::VAR, src1Val);
                    instr.src2 = nullptr;
                }
                else if (src1Val == "1" || src2Val == "1") {
                    instr.op = IROp::ASSIGN;
                    instr.src1 = std::make_unique<IROperand>(IROperand::Type::CONST, "1");
                    instr.src2 = nullptr;
                }
                else if (src1Val == "0") {
                    instr.op = IROp::ASSIGN;
                    instr.src1 = std::make_unique<IROperand>(IROperand::Type::VAR, src2Val);
                    instr.src2 = nullptr;
                }
                else if (src2Val == "0") {
                    instr.op = IROp::ASSIGN;
                    instr.src1 = std::make_unique<IROperand>(IROperand::Type::VAR, src1Val);
                    instr.src2 = nullptr;
                }
            }
            else if (instr.op == IROp::XOR) {
                if (src1Val == src2Val) {
                    // x ^ x = 0
                    instr.op = IROp::ASSIGN;
                    instr.src1 = std::make_unique<IROperand>(IROperand::Type::CONST, "0");
                    instr.src2 = nullptr;
                }
                else if (src1Val == "0") {
                    // 0 ^ x = x
                    instr.op = IROp::ASSIGN;
                    instr.src1 = std::make_unique<IROperand>(IROperand::Type::VAR, src2Val);
                    instr.src2 = nullptr;
                }
                else if (src2Val == "0") {
                    // x ^ 0 = x
                    instr.op = IROp::ASSIGN;
                    instr.src1 = std::make_unique<IROperand>(IROperand::Type::VAR, src1Val);
                    instr.src2 = nullptr;
                }
            }
            else if (instr.op == IROp::ADD) {
                if (src1Val == "0") {
                    instr.op = IROp::ASSIGN;
                    instr.src1 = std::make_unique<IROperand>(IROperand::Type::VAR, src2Val);
                    instr.src2 = nullptr;
                }
                else if (src2Val == "0") {
                    instr.op = IROp::ASSIGN;
                    instr.src1 = std::make_unique<IROperand>(IROperand::Type::VAR, src1Val);
                    instr.src2 = nullptr;
                }
            }
            else if (instr.op == IROp::SUB) {
                if (src1Val == src2Val) {
                    instr.op = IROp::ASSIGN;
                    instr.src1 = std::make_unique<IROperand>(IROperand::Type::CONST, "0");
                    instr.src2 = nullptr;
                }
                else if (src2Val == "0") {
                    instr.op = IROp::ASSIGN;
                    instr.src1 = std::make_unique<IROperand>(IROperand::Type::VAR, src1Val);
                    instr.src2 = nullptr;
                }
            }
            else if (instr.op == IROp::MUL) {
                if (src1Val == "0" || src2Val == "0") {
                    instr.op = IROp::ASSIGN;
                    instr.src1 = std::make_unique<IROperand>(IROperand::Type::CONST, "0");
                    instr.src2 = nullptr;
                }
                else if (src1Val == "1") {
                    instr.op = IROp::ASSIGN;
                    instr.src1 = std::make_unique<IROperand>(IROperand::Type::VAR, src2Val);
                    instr.src2 = nullptr;
                }
                else if (src2Val == "1") {
                    instr.op = IROp::ASSIGN;
                    instr.src1 = std::make_unique<IROperand>(IROperand::Type::VAR, src1Val);
                    instr.src2 = nullptr;
                }
            }
            else if (instr.op == IROp::DIV) {
                if (src1Val == src2Val) {
                    instr.op = IROp::ASSIGN;
                    instr.src1 = std::make_unique<IROperand>(IROperand::Type::CONST, "1");
                    instr.src2 = nullptr;
                }
                else if (src2Val == "1") {
                    instr.op = IROp::ASSIGN;
                    instr.src1 = std::make_unique<IROperand>(IROperand::Type::VAR, src1Val);
                    instr.src2 = nullptr;
                }
            }
        }
    }
}

void IROptimizer::redundantAssignmentElimination(IRModule* module) {
    for (auto block : module->blocks) {
        auto& instrs = block->instrs;
        for (auto it = instrs.begin(); it != instrs.end(); ) {
            if (it->op == IROp::ASSIGN &&
                it->dest->type == IROperand::Type::VAR &&
                it->src1->type == IROperand::Type::VAR &&
                it->dest->value == it->src1->value) {
                it = instrs.erase(it);
            } else {
                ++it;
            }
        }
    }
}

void IROptimizer::deadCodeElimination(IRModule* module) {
    bool changed;
    do {
        changed = false;

        std::unordered_set<std::string> usedVars;

        for (const auto& pair : module->vars) {
            const std::string& name = pair.first;
            if (module->isOutput(name)) {
                usedVars.insert(name);
            }
        }

        for (auto block : module->blocks) {
            for (const auto& instr : block->instrs) {
                if (instr.src1 && instr.src1->type == IROperand::Type::VAR) {
                    usedVars.insert(instr.src1->value);
                }
                if (instr.src2 && instr.src2->type == IROperand::Type::VAR) {
                    usedVars.insert(instr.src2->value);
                }
            }
        }

        bool propagationChanged;
        do {
            propagationChanged = false;
            for (auto block : module->blocks) {
                for (const auto& instr : block->instrs) {
                    if (instr.dest && instr.dest->type == IROperand::Type::VAR) {
                        if (usedVars.count(instr.dest->value)) {
                            if (instr.src1 && instr.src1->type == IROperand::Type::VAR) {
                                if (usedVars.insert(instr.src1->value).second) {
                                    propagationChanged = true;
                                }
                            }
                            if (instr.src2 && instr.src2->type == IROperand::Type::VAR) {
                                if (usedVars.insert(instr.src2->value).second) {
                                    propagationChanged = true;
                                }
                            }
                        }
                    }
                }
            }
        } while (propagationChanged);
        for (auto block : module->blocks) {
            auto& instrs = block->instrs;
            for (auto it = instrs.begin(); it != instrs.end(); ) {
                bool keep = false;

                if (it->dest && it->dest->type == IROperand::Type::VAR) {
                    keep = usedVars.count(it->dest->value) > 0;
                }

                if (!keep) {
                    it = instrs.erase(it);
                    changed = true;
                }
                else {
                    ++it;
                }
            }
        }
        std::vector<std::string> varsToRemove;
        for (const auto& pair : module->vars) {
            const std::string& name = pair.first;
            if (module->isWire(name) && usedVars.count(name) == 0) {
                varsToRemove.push_back(name);
            }
        }

        for (const auto& name : varsToRemove) {
            module->vars.erase(name);
            module->varTypes.erase(name);
            changed = true;
        }

    } while (changed);
}

std::string IROptimizer::getExprSignature(IRInstruction* instr) {
    if (!instr || instr->op == IROp::ASSIGN) return "";

    std::string sig = std::to_string(static_cast<int>(instr->op));

    if (instr->src1) {
        if (instr->src1->type == IROperand::Type::VAR) {
            sig += "V" + instr->src1->value;
        } else if (instr->src1->type == IROperand::Type::CONST) {
            sig += "C" + instr->src1->value;
        }
    }

    if (instr->src2) {
        if (instr->src2->type == IROperand::Type::VAR) {
            sig += "V" + instr->src2->value;
        } else if (instr->src2->type == IROperand::Type::CONST) {
            sig += "C" + instr->src2->value;
        }
    }

    return sig;
}

void IROptimizer::commonSubexpressionElimination(IRModule* module) {
    for (auto block : module->blocks) {
        auto& instrs = block->instrs;
        std::unordered_map<std::string, std::string> exprMap;
        
        std::unordered_map<std::string, size_t> exprPos;

        for (size_t i = 0; i < instrs.size(); ++i) {
            auto& instr = instrs[i];
            
            if (instr.op == IROp::ASSIGN) {
                continue;
            }

            std::string sig = getExprSignature(&instr);
            if (sig.empty()) {
                continue;
            }

            auto mapIt = exprMap.find(sig);
            if (mapIt != exprMap.end()) {
                std::string existingVar = mapIt->second;
                std::string destVar = instr.dest->value;
                
                auto posIt = exprPos.find(sig);
                if (posIt != exprPos.end() && posIt->second < i) {
                    instr = IRInstruction(IROp::ASSIGN,
                        std::make_unique<IROperand>(IROperand::Type::VAR, destVar),
                        std::make_unique<IROperand>(IROperand::Type::VAR, existingVar));
                } else {
                    exprMap[sig] = destVar;
                    exprPos[sig] = i;
                }
            } else {
                if (instr.dest && instr.dest->type == IROperand::Type::VAR) {
                    exprMap[sig] = instr.dest->value;
                    exprPos[sig] = i;
                }
            }
        }
    }
}