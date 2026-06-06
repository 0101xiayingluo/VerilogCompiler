#pragma once
#include "ast.h"
#include <string>
#include <sstream>
#include <unordered_map>
#include <set>

class DotGenerator {
public:
    DotGenerator();
    std::string generate(ModuleNode* module);

private:
    int nodeCounter;
    std::unordered_map<std::string, std::string> nodeIds;
    std::set<std::string> processedNodes;

    std::string generateModule(ModuleNode* module);
    std::string generateExpression(ExprNode* expr, std::stringstream& edges);
    std::string getNodeId(const std::string& name);
    std::string newTempNode();

    std::string opToLabel(const std::string& op);
    std::string opToShape(const std::string& op);
};