/**
 * CVM++ — Stack-Based Virtual Machine & Bytecode Compiler in C++
 * Author: Hardik Jain
 */

#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
#include "compiler.h"
#include "lexer.h"
#include "parser.h"
#include "vm.h"

struct RunOptions {
    bool debugMode = false;
    bool disassemble = false;
    bool benchmark = false;
};

void runSource(const std::string& source, const RunOptions& opts) {
    auto t0 = std::chrono::high_resolution_clock::now();

    // Stage 1: Lex
    auto tokens = tokenize(source);

    // Stage 2: Parse
    Parser parser(tokens);
    auto ast = parser.parse();

    if (opts.debugMode) {
        std::cout << "[DEBUG] Parsed " << ast->statements.size()
                  << " top-level statements.\n";
    }

    // Stage 3: Compile
    Compiler compiler;
    auto bytecode = compiler.compile(ast.get());

    auto tCompile = std::chrono::high_resolution_clock::now();

    if (opts.debugMode) {
        std::cout << "[DEBUG] Compiled to "
                  << bytecode.instructions.size() << " instructions.\n";
        std::cout << "[DEBUG] Variables: ";
        for (const auto& v : bytecode.varTable) std::cout << v << " ";
        std::cout << "\n";
    }

    if (opts.disassemble) {
        std::cout << Compiler::disassemble(bytecode) << "\n";
    }

    // Stage 4: Execute
    VM vm;
    vm.execute(bytecode);

    auto tEnd = std::chrono::high_resolution_clock::now();

    if (opts.benchmark) {
        auto compileUs = std::chrono::duration_cast<std::chrono::microseconds>(tCompile - t0).count();
        auto execUs = std::chrono::duration_cast<std::chrono::microseconds>(tEnd - tCompile).count();
        const auto& st = vm.getStats();
        std::cout << "\n--- CVM++ Execution Benchmark ---\n"
                  << "Compile time        : " << compileUs << " us\n"
                  << "Execution time      : " << execUs << " us\n"
                  << "Instructions run    : " << st.instructionsExecuted << "\n"
                  << "Function calls      : " << st.functionCalls << "\n"
                  << "Max operand stack   : " << st.maxStackDepth << "\n";
    }
}

void printUsage(const char* progName) {
    std::cout << "CVM++ Bytecode Compiler & Stack VM (by Hardik Jain)\n"
              << "Usage: " << progName << " [options] [script.cvm ...]\n\n"
              << "Options:\n"
              << "  --debug         Print parser and compiler diagnostics\n"
              << "  --disassemble   Print human-readable bytecode disassembly\n"
              << "  --benchmark     Print compilation and VM execution metrics\n"
              << "  --help          Show this help message\n";
}

int main(int argc, char* argv[]) {
    RunOptions opts;
    std::vector<std::string> files;

    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--debug") {
            opts.debugMode = true;
        } else if (arg == "--disassemble") {
            opts.disassemble = true;
        } else if (arg == "--benchmark") {
            opts.benchmark = true;
        } else if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            return 0;
        } else {
            files.push_back(arg);
        }
    }

    if (files.empty()) {
        std::cout << "==========================================\n";
        std::cout << "  CVM++ Interactive REPL (by Hardik Jain)\n";
        std::cout << "  Type 'exit' to quit\n";
        std::cout << "==========================================\n";

        std::string accumulated;
        int braceDepth = 0;

        while (true) {
            std::cout << (braceDepth > 0 ? "... " : ">> ");
            std::string line;
            if (!std::getline(std::cin, line)) break;

            if (line == "exit") break;
            if (line.empty()) continue;

            for (char c : line) {
                if (c == '{') braceDepth++;
                else if (c == '}') braceDepth--;
            }

            accumulated += line + "\n";

            char last = line.back();
            if (braceDepth <= 0 && (last == ';' || last == '}')) {
                braceDepth = 0;
                try {
                    runSource(accumulated, opts);
                } catch (const std::exception& e) {
                    std::cerr << e.what() << "\n";
                }
                accumulated.clear();
            }
        }
    } else {
        for (const auto& path : files) {
            std::ifstream file(path);
            if (!file.is_open()) {
                std::cerr << "Error: Cannot open file '" << path << "'\n";
                return 1;
            }

            std::stringstream ss;
            ss << file.rdbuf();

            try {
                runSource(ss.str(), opts);
            } catch (const std::exception& e) {
                std::cerr << "Error in '" << path << "': " << e.what() << "\n";
                return 1;
            }
        }
    }

    return 0;
}
