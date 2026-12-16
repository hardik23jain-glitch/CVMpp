/**
 * CVM++ — Stack-Based Virtual Machine & Bytecode Compiler in C++17
 * Author: Hardik Jain
 */

#pragma once
#include "parser.h"
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

enum class Opcode : uint8_t {
    PUSH,           // Push constant integer onto stack
    PUSH_STR,       // Push constant string (index into stringPool) onto stack
    PUSH_BOOL,      // Push constant boolean (0 or 1) onto stack
    LOAD,           // Load global variable onto stack
    STORE,          // Pop stack top and store into global variable
    LOAD_LOCAL,     // Load local variable (relative to frame base)
    STORE_LOCAL,    // Store stack top into local variable (relative to frame base)
    ADD,            // Pop b, a; push a + b
    SUB,            // Pop b, a; push a - b
    MUL,            // Pop b, a; push a * b
    DIV,            // Pop b, a; push a / b
    MOD,            // Pop b, a; push a % b
    EQ,             // Pop b, a; push (a == b)
    NEQ,            // Pop b, a; push (a != b)
    LT,             // Pop b, a; push (a < b)
    GT,             // Pop b, a; push (a > b)
    LTE,            // Pop b, a; push (a <= b)
    GTE,            // Pop b, a; push (a >= b)
    AND,            // Pop b, a; push (a && b)
    OR,             // Pop b, a; push (a || b)
    NOT,            // Pop a; push (!a)
    PRINT,          // Pop stack top and print formatted value
    INPUT,          // Read integer from stdin into global variable
    INPUT_LOCAL,    // Read integer from stdin into local variable
    JUMP,           // Unconditional jump to instruction index
    JUMP_IF_FALSE,  // Pop top; if falsey, jump to instruction index
    CALL,           // Call function at index operand (with arg count in operand2)
    RET,            // Return from current function frame with top-of-stack value
    HALT            // Stop VM execution
};

struct Instruction {
    Opcode op;
    int operand = 0;
    int operand2 = 0;
    int line = 1;
};

struct FunctionInfo {
    std::string name;
    int entryIp = 0;
    int arity = 0;
    int localCount = 0;
};

struct Bytecode {
    std::vector<Instruction> instructions;
    std::vector<std::string> varTable;
    std::vector<std::string> stringPool;
    std::vector<FunctionInfo> functions;
};

class Compiler {
    Bytecode bc;
    std::unordered_map<std::string, int> funcTable;

    // Local scope tracking when compiling inside a function
    bool inFunction = false;
    std::vector<std::string> localVars;

    int getOrAddGlobalVar(const std::string& name);
    int resolveGlobalVar(const std::string& name, int line) const;
    int getOrAddLocalVar(const std::string& name);
    int resolveLocalVar(const std::string& name) const;
    int addStringConstant(const std::string& str);

    void compileNode(const ASTNode* node);
    void compileBlock(const std::vector<NodePtr>& block);

public:
    Bytecode compile(const ProgramNode* program);
    static std::string disassemble(const Bytecode& bc);
};
