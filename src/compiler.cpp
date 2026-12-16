/**
 * CVM++ — Stack-Based Virtual Machine & Bytecode Compiler in C++17
 * Author: Hardik Jain
 */

#include "compiler.h"
#include <iomanip>
#include <sstream>
#include <stdexcept>

int Compiler::getOrAddGlobalVar(const std::string& name) {
    for (int i = 0; i < static_cast<int>(bc.varTable.size()); i++) {
        if (bc.varTable[i] == name) return i;
    }
    bc.varTable.push_back(name);
    return static_cast<int>(bc.varTable.size()) - 1;
}

int Compiler::resolveGlobalVar(const std::string& name, int line) const {
    for (int i = 0; i < static_cast<int>(bc.varTable.size()); i++) {
        if (bc.varTable[i] == name) return i;
    }
    throw std::runtime_error(
        "Compile Error [Line " + std::to_string(line) +
        "]: Undefined variable '" + name + "'"
    );
}

int Compiler::getOrAddLocalVar(const std::string& name) {
    for (int i = 0; i < static_cast<int>(localVars.size()); i++) {
        if (localVars[i] == name) return i;
    }
    localVars.push_back(name);
    return static_cast<int>(localVars.size()) - 1;
}

int Compiler::resolveLocalVar(const std::string& name) const {
    for (int i = 0; i < static_cast<int>(localVars.size()); i++) {
        if (localVars[i] == name) return i;
    }
    return -1;
}

int Compiler::addStringConstant(const std::string& str) {
    for (int i = 0; i < static_cast<int>(bc.stringPool.size()); i++) {
        if (bc.stringPool[i] == str) return i;
    }
    bc.stringPool.push_back(str);
    return static_cast<int>(bc.stringPool.size()) - 1;
}

void Compiler::compileBlock(const std::vector<NodePtr>& block) {
    for (const auto& stmt : block) {
        compileNode(stmt.get());
    }
}

void Compiler::compileNode(const ASTNode* node) {
    int ln = node->line;

    if (auto* n = dynamic_cast<const NumberNode*>(node)) {
        bc.instructions.push_back({Opcode::PUSH, n->value, 0, ln});
    }
    else if (auto* n = dynamic_cast<const StringNode*>(node)) {
        int idx = addStringConstant(n->value);
        bc.instructions.push_back({Opcode::PUSH_STR, idx, 0, ln});
    }
    else if (auto* n = dynamic_cast<const BoolNode*>(node)) {
        bc.instructions.push_back({Opcode::PUSH_BOOL, n->value ? 1 : 0, 0, ln});
    }
    else if (auto* n = dynamic_cast<const VarNode*>(node)) {
        if (inFunction) {
            int localIdx = resolveLocalVar(n->name);
            if (localIdx != -1) {
                bc.instructions.push_back({Opcode::LOAD_LOCAL, localIdx, 0, ln});
                return;
            }
        }
        int globalIdx = resolveGlobalVar(n->name, ln);
        bc.instructions.push_back({Opcode::LOAD, globalIdx, 0, ln});
    }
    else if (auto* n = dynamic_cast<const UnaryOpNode*>(node)) {
        compileNode(n->operand.get());
        if (n->op == "!") {
            bc.instructions.push_back({Opcode::NOT, 0, 0, ln});
        }
    }
    else if (auto* n = dynamic_cast<const BinaryOpNode*>(node)) {
        compileNode(n->left.get());
        compileNode(n->right.get());
        if      (n->op == "+")  bc.instructions.push_back({Opcode::ADD, 0, 0, ln});
        else if (n->op == "-")  bc.instructions.push_back({Opcode::SUB, 0, 0, ln});
        else if (n->op == "*")  bc.instructions.push_back({Opcode::MUL, 0, 0, ln});
        else if (n->op == "/")  bc.instructions.push_back({Opcode::DIV, 0, 0, ln});
        else if (n->op == "%")  bc.instructions.push_back({Opcode::MOD, 0, 0, ln});
        else if (n->op == "==") bc.instructions.push_back({Opcode::EQ,  0, 0, ln});
        else if (n->op == "!=") bc.instructions.push_back({Opcode::NEQ, 0, 0, ln});
        else if (n->op == "<")  bc.instructions.push_back({Opcode::LT,  0, 0, ln});
        else if (n->op == ">")  bc.instructions.push_back({Opcode::GT,  0, 0, ln});
        else if (n->op == "<=") bc.instructions.push_back({Opcode::LTE, 0, 0, ln});
        else if (n->op == ">=") bc.instructions.push_back({Opcode::GTE, 0, 0, ln});
        else if (n->op == "&&") bc.instructions.push_back({Opcode::AND, 0, 0, ln});
        else if (n->op == "||") bc.instructions.push_back({Opcode::OR,  0, 0, ln});
    }
    else if (auto* n = dynamic_cast<const AssignNode*>(node)) {
        compileNode(n->expr.get());
        if (inFunction) {
            if (n->isDeclaration) {
                int idx = getOrAddLocalVar(n->name);
                bc.instructions.push_back({Opcode::STORE_LOCAL, idx, 0, ln});
            } else {
                int localIdx = resolveLocalVar(n->name);
                if (localIdx != -1) {
                    bc.instructions.push_back({Opcode::STORE_LOCAL, localIdx, 0, ln});
                } else {
                    int globalIdx = resolveGlobalVar(n->name, ln);
                    bc.instructions.push_back({Opcode::STORE, globalIdx, 0, ln});
                }
            }
        } else {
            int idx = n->isDeclaration ? getOrAddGlobalVar(n->name)
                                       : resolveGlobalVar(n->name, ln);
            bc.instructions.push_back({Opcode::STORE, idx, 0, ln});
        }
    }
    else if (auto* n = dynamic_cast<const PrintNode*>(node)) {
        compileNode(n->expr.get());
        bc.instructions.push_back({Opcode::PRINT, 0, 0, ln});
    }
    else if (auto* n = dynamic_cast<const InputNode*>(node)) {
        if (inFunction) {
            int localIdx = resolveLocalVar(n->varName);
            if (localIdx != -1) {
                bc.instructions.push_back({Opcode::INPUT_LOCAL, localIdx, 0, ln});
                return;
            }
        }
        int idx = resolveGlobalVar(n->varName, ln);
        bc.instructions.push_back({Opcode::INPUT, idx, 0, ln});
    }
    else if (auto* n = dynamic_cast<const IfNode*>(node)) {
        compileNode(n->condition.get());
        int jifIdx = static_cast<int>(bc.instructions.size());
        bc.instructions.push_back({Opcode::JUMP_IF_FALSE, 0, 0, ln});

        compileBlock(n->thenBlock);

        if (!n->elseBlock.empty()) {
            int jumpIdx = static_cast<int>(bc.instructions.size());
            bc.instructions.push_back({Opcode::JUMP, 0, 0, ln});
            bc.instructions[jifIdx].operand = static_cast<int>(bc.instructions.size());
            compileBlock(n->elseBlock);
            bc.instructions[jumpIdx].operand = static_cast<int>(bc.instructions.size());
        } else {
            bc.instructions[jifIdx].operand = static_cast<int>(bc.instructions.size());
        }
    }
    else if (auto* n = dynamic_cast<const WhileNode*>(node)) {
        int loopStart = static_cast<int>(bc.instructions.size());
        compileNode(n->condition.get());
        int jifIdx = static_cast<int>(bc.instructions.size());
        bc.instructions.push_back({Opcode::JUMP_IF_FALSE, 0, 0, ln});

        compileBlock(n->body);
        bc.instructions.push_back({Opcode::JUMP, loopStart, 0, ln});
        bc.instructions[jifIdx].operand = static_cast<int>(bc.instructions.size());
    }
    else if (auto* n = dynamic_cast<const FunctionNode*>(node)) {
        if (inFunction) {
            throw std::runtime_error(
                "Compile Error [Line " + std::to_string(ln) +
                "]: Nested function declarations are not supported"
            );
        }
        if (funcTable.count(n->name)) {
            throw std::runtime_error(
                "Compile Error [Line " + std::to_string(ln) +
                "]: Duplicate function '" + n->name + "'"
            );
        }

        // Jump over function body during normal top-level flow
        int skipJumpIdx = static_cast<int>(bc.instructions.size());
        bc.instructions.push_back({Opcode::JUMP, 0, 0, ln});

        int funcIdx = static_cast<int>(bc.functions.size());
        funcTable[n->name] = funcIdx;

        FunctionInfo info;
        info.name = n->name;
        info.entryIp = static_cast<int>(bc.instructions.size());
        info.arity = static_cast<int>(n->params.size());
        bc.functions.push_back(info);

        inFunction = true;
        localVars.clear();
        for (const auto& param : n->params) {
            getOrAddLocalVar(param);
        }

        compileBlock(n->body);

        // Implicit return 0 if function reaches end without explicit return
        bc.instructions.push_back({Opcode::PUSH, 0, 0, ln});
        bc.instructions.push_back({Opcode::RET, 0, 0, ln});

        bc.functions[funcIdx].localCount = static_cast<int>(localVars.size());
        inFunction = false;
        localVars.clear();

        bc.instructions[skipJumpIdx].operand = static_cast<int>(bc.instructions.size());
    }
    else if (auto* n = dynamic_cast<const ReturnNode*>(node)) {
        if (!inFunction) {
            throw std::runtime_error(
                "Compile Error [Line " + std::to_string(ln) +
                "]: 'return' used outside of a function"
            );
        }
        compileNode(n->expr.get());
        bc.instructions.push_back({Opcode::RET, 0, 0, ln});
    }
    else if (auto* n = dynamic_cast<const CallNode*>(node)) {
        auto it = funcTable.find(n->callee);
        if (it == funcTable.end()) {
            throw std::runtime_error(
                "Compile Error [Line " + std::to_string(ln) +
                "]: Call to undefined function '" + n->callee + "'"
            );
        }
        int funcIdx = it->second;
        int expectedArity = bc.functions[funcIdx].arity;
        if (static_cast<int>(n->args.size()) != expectedArity) {
            throw std::runtime_error(
                "Compile Error [Line " + std::to_string(ln) +
                "]: Function '" + n->callee + "' expects " +
                std::to_string(expectedArity) + " argument(s), got " +
                std::to_string(n->args.size())
            );
        }
        for (const auto& arg : n->args) {
            compileNode(arg.get());
        }
        bc.instructions.push_back({Opcode::CALL, funcIdx, static_cast<int>(n->args.size()), ln});
    }
    else if (auto* n = dynamic_cast<const ProgramNode*>(node)) {
        compileBlock(n->statements);
        bc.instructions.push_back({Opcode::HALT, 0, 0, ln});
    }
}

Bytecode Compiler::compile(const ProgramNode* program) {
    compileNode(program);
    return std::move(bc);
}

std::string Compiler::disassemble(const Bytecode& bc) {
    std::ostringstream out;
    out << "=== CVM++ Bytecode Disassembly ===\n";
    if (!bc.functions.empty()) {
        out << "Functions:\n";
        for (size_t i = 0; i < bc.functions.size(); i++) {
            out << "  [" << i << "] " << bc.functions[i].name
                << "(arity=" << bc.functions[i].arity
                << ", locals=" << bc.functions[i].localCount
                << ", entry=" << bc.functions[i].entryIp << ")\n";
        }
    }
    if (!bc.varTable.empty()) {
        out << "Globals: ";
        for (size_t i = 0; i < bc.varTable.size(); i++) {
            out << "[" << i << ":" << bc.varTable[i] << "] ";
        }
        out << "\n";
    }
    out << "Instructions (" << bc.instructions.size() << "):\n";

    auto opName = [](Opcode op) -> const char* {
        switch (op) {
            case Opcode::PUSH:          return "PUSH";
            case Opcode::PUSH_STR:      return "PUSH_STR";
            case Opcode::PUSH_BOOL:     return "PUSH_BOOL";
            case Opcode::LOAD:          return "LOAD";
            case Opcode::STORE:         return "STORE";
            case Opcode::LOAD_LOCAL:    return "LOAD_LOCAL";
            case Opcode::STORE_LOCAL:   return "STORE_LOCAL";
            case Opcode::ADD:           return "ADD";
            case Opcode::SUB:           return "SUB";
            case Opcode::MUL:           return "MUL";
            case Opcode::DIV:           return "DIV";
            case Opcode::MOD:           return "MOD";
            case Opcode::EQ:            return "EQ";
            case Opcode::NEQ:           return "NEQ";
            case Opcode::LT:            return "LT";
            case Opcode::GT:            return "GT";
            case Opcode::LTE:           return "LTE";
            case Opcode::GTE:           return "GTE";
            case Opcode::AND:           return "AND";
            case Opcode::OR:            return "OR";
            case Opcode::NOT:           return "NOT";
            case Opcode::PRINT:         return "PRINT";
            case Opcode::INPUT:         return "INPUT";
            case Opcode::INPUT_LOCAL:   return "INPUT_LOCAL";
            case Opcode::JUMP:          return "JUMP";
            case Opcode::JUMP_IF_FALSE: return "JUMP_IF_FALSE";
            case Opcode::CALL:          return "CALL";
            case Opcode::RET:           return "RET";
            case Opcode::HALT:          return "HALT";
        }
        return "UNKNOWN";
    };

    for (size_t ip = 0; ip < bc.instructions.size(); ip++) {
        const auto& ins = bc.instructions[ip];
        out << "  " << std::setw(4) << std::setfill('0') << ip
            << "  [L" << ins.line << "]  "
            << std::left << std::setw(15) << std::setfill(' ') << opName(ins.op);

        switch (ins.op) {
            case Opcode::PUSH:
            case Opcode::PUSH_BOOL:
            case Opcode::LOAD_LOCAL:
            case Opcode::STORE_LOCAL:
            case Opcode::INPUT_LOCAL:
            case Opcode::JUMP:
            case Opcode::JUMP_IF_FALSE:
                out << ins.operand;
                break;
            case Opcode::PUSH_STR:
                out << ins.operand << " ("" << bc.stringPool[ins.operand] << "")";
                break;
            case Opcode::LOAD:
            case Opcode::STORE:
            case Opcode::INPUT:
                out << ins.operand << " (" << bc.varTable[ins.operand] << ")";
                break;
            case Opcode::CALL:
                out << bc.functions[ins.operand].name << " (args=" << ins.operand2 << ")";
                break;
            default:
                break;
        }
        out << "\n";
    }
    return out.str();
}
