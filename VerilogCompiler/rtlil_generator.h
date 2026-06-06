#pragma once
#include "ir.h"
#include <string>
#include <unordered_map>
#include <set>
#include <sstream>

class RTLILGenerator {
public:
    RTLILGenerator();
    std::string generate(IRModule* module);

private:
    int wireCounter;
    int cellCounter;
    std::set<std::string> wires;
    std::unordered_map<std::string, std::string> varToWire;

    std::string generateModule(IRModule* module);
    std::string generateOperand(IROperand* operand, std::stringstream& ss);
    std::string generateInstruction(IRInstruction* instr, std::stringstream& ss, std::stringstream& connections);

    std::string newWire();
    std::string newCell();
    std::string opToCellType(IROp op);
};