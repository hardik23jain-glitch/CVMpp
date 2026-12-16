/**
 * CVM++ — Stack-Based Virtual Machine & Bytecode Compiler in C++17
 * Author: Hardik Jain
 */

#pragma once
#include "compiler.h"
#include <ostream>
#include <string>
#include <variant>
#include <vector>

struct Value {
    enum class Type { INT, BOOL, STRING };
    Type type = Type::INT;
    int intVal = 0;
    bool boolVal = false;
    std::string strVal;

    static Value fromInt(int v) {
        Value val;
        val.type = Type::INT;
        val.intVal = v;
        return val;
    }

    static Value fromBool(bool b) {
        Value val;
        val.type = Type::BOOL;
        val.boolVal = b;
        return val;
    }

    static Value fromString(std::string s) {
        Value val;
        val.type = Type::STRING;
        val.strVal = std::move(s);
        return val;
    }

    bool isTruthy() const {
        if (type == Type::BOOL) return boolVal;
        if (type == Type::INT) return intVal != 0;
        return !strVal.empty();
    }

    std::string toString() const {
        if (type == Type::INT) return std::to_string(intVal);
        if (type == Type::BOOL) return boolVal ? "true" : "false";
        return strVal;
    }
};

struct CallFrame {
    size_t returnIp = 0;
    std::vector<Value> locals;
};

struct VMStats {
    size_t instructionsExecuted = 0;
    size_t maxStackDepth = 0;
    size_t functionCalls = 0;
};

class VM {
    std::vector<Value> stack;
    std::vector<Value> variables;
    std::vector<CallFrame> callStack;
    VMStats stats;

    void push(Value v);
    Value pop(int line);
    int popInt(int line, const std::string& opName);

public:
    void execute(const Bytecode& bc, std::ostream* outStream = nullptr, std::istream* inStream = nullptr);
    const VMStats& getStats() const { return stats; }
};
