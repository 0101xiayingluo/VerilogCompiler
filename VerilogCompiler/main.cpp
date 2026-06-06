#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include "lexer.h"
#include "parser.h"
#include "ir.h"
#include "optimizer.h"
#include "rtlil_generator.h"
#include "dot_generator.h"

void printUsage() {
    std::cout << "Usage: VerilogCompiler.exe <input.v> [output.il] [--dot output.dot]\n";
    std::cout << "Examples:\n";
    std::cout << "  VerilogCompiler.exe test/carry.v carry_my.il\n";
    std::cout << "  VerilogCompiler.exe test/carry.v carry_my.il --dot carry.dot\n";
}

std::string readFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file: " + filename);
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

void writeFile(const std::string& filename, const std::string& content) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot write to file: " + filename);
    }
    file << content;
}

int main(int argc, char* argv[]) {
    try {
        if (argc < 2) {
            printUsage();
            return 1;
        }

        std::string inputFile = argv[1];
        std::string outputFile = (argc >= 3) ? argv[2] : "output.il";
        std::string dotFile = "";

        // Check for --dot option
        for (int i = 3; i < argc; i++) {
            std::string arg = argv[i];
            if (arg == "--dot" && i + 1 < argc) {
                dotFile = argv[i + 1];
                i++;
            }
        }

        std::cout << "Reading Verilog file: " << inputFile << std::endl;
        std::string source = readFile(inputFile);

        std::cout << "Parsing Verilog code..." << std::endl;
        Parser parser(source);
        auto module = parser.parse();

        std::cout << "Generating IR..." << std::endl;
        IRGenerator irGenerator;
        auto irModule = irGenerator.generate(module.get());

        std::cout << "Optimizing IR..." << std::endl;
        IROptimizer optimizer;
        optimizer.optimize(irModule.get());

        std::cout << "Generating RTLIL..." << std::endl;
        RTLILGenerator generator;
        std::string rtlil = generator.generate(irModule.get());

        std::cout << "Writing to file: " << outputFile << std::endl;
        writeFile(outputFile, rtlil);

        // Generate DOT file
        if (!dotFile.empty()) {
            std::cout << "Generating DOT file: " << dotFile << std::endl;
            DotGenerator dotGen;
            std::string dot = dotGen.generate(module.get());
            writeFile(dotFile, dot);
            std::cout << "DOT file generated. To create PNG: dot -Tpng " << dotFile << " -o " << dotFile << ".png" << std::endl;
        }

        std::cout << "Success! Generated RTLIL code." << std::endl;

        return 0;
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}