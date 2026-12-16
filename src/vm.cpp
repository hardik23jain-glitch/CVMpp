/**
 * CVM++ — Stack-Based Virtual Machine & Bytecode Compiler in C++17
 * Author: Hardik Jain
 */

#include "vm.h"
#include <iostream>
#include <stdexcept>

void VM::push(Value v) {
    stack.push_back(std::move(v));
    if (stack.size() > stats.maxStackDepth) {
        stats.maxStackDepth = stack.size();
    }
}

Value VM::pop(int line) {
    if (stack.empty()) {
        throw std::runtime_error(
            "Runtime Error [Line " + std::to_string(line) + "]: Stack underflow"
        );
    }
    Value v = std::move(stack.back());
    stack.pop_back();
    return v;
}

int VM::popInt(int line, const std::string& opName) {
    Value v = pop(line);
    if (v.type == Value::Type::INT) return v.intVal;
    if (v.type == Value::Type::BOOL) return v.boolVal ? 1 : 0;
    throw std::runtime_error(
        "Runtime Error [Line " + std::to_string(line) +
        "]: Operator '" + opName + "' expects numeric operands, got string"
    );
}

void VM::execute(const Bytecode& bc, std::ostream* outStream, std::istream* inStream) {
    std::ostream& out = outStream ? *outStream : std::cout;
    std::istream& in = inStream ? *inStream : std::cin;

    stack.clear();
    callStack.clear();
    stats = VMStats{};
    variables.assign(bc.varTable.size(), Value::fromInt(0));

    size_t ip = 0;
    constexpr size_t MAX_CALL_DEPTH = 1024;

    while (ip < bc.instructions.size()) {
        const auto& instr = bc.instructions[ip];
        int ln = instr.line;
        stats.instructionsExecuted++;

        switch (instr.op) {
            case Opcode::PUSH:
                push(Value::fromInt(instr.operand));
                break;

            case Opcode::PUSH_STR:
                push(Value::fromString(bc.stringPool[instr.operand]));
                break;

            case Opcode::PUSH_BOOL:
                push(Value::fromBool(instr.operand != 0));
                break;

            case Opcode::LOAD:
                push(variables[instr.operand]);
                break;

            case Opcode::STORE:
                variables[instr.operand] = pop(ln);
                break;

            case Opcode::LOAD_LOCAL:
                if (callStack.empty() || instr.operand >= static_cast<int>(callStack.back().locals.size())) {
                    throw std::runtime_error("Runtime Error [Line " + std::to_string(ln) + "]: Invalid local variable access");
                }
                push(callStack.back().locals[instr.operand]);
                break;

            case Opcode::STORE_LOCAL:
                if (callStack.empty() || instr.operand >= static_cast<int>(callStack.back().locals.size())) {
                    throw std::runtime_error("Runtime Error [Line " + std::to_string(ln) + "]: Invalid local variable store");
                }
                callStack.back().locals[instr.operand] = pop(ln);
                break;

            case Opcode::ADD: {
                Value b = pop(ln);
                Value a = pop(ln);
                if (a.type == Value::Type::STRING || b.type == Value::Type::STRING) {
                    push(Value::fromString(a.toString() + b.toString()));
                } else {
                    int ia = (a.type == Value::Type::BOOL) ? (a.boolVal ? 1 : 0) : a.intVal;
                    int ib = (b.type == Value::Type::BOOL) ? (b.boolVal ? 1 : 0) : b.intVal;
                    push(Value::fromInt(ia + ib));
                }
                break;
            }

            case Opcode::SUB: {
                int b = popInt(ln, "-");
                int a = popInt(ln, "-");
                push(Value::fromInt(a - b));
                break;
            }

            case Opcode::MUL: {
                int b = popInt(ln, "*");
                int a = popInt(ln, "*");
                push(Value::fromInt(a * b));
                break;
            }

            case Opcode::DIV: {
                int b = popInt(ln, "/");
                int a = popInt(ln, "/");
                if (b == 0) {
                    throw std::runtime_error(
                        "Runtime Error [Line " + std::to_string(ln) + "]: Division by zero"
                    );
                }
                push(Value::fromInt(a / b));
                break;
            }

            case Opcode::MOD: {
                int b = popInt(ln, "%");
                int a = popInt(ln, "%");
                if (b == 0) {
                    throw std::runtime_error(
                        "Runtime Error [Line " + std::to_string(ln) + "]: Modulo by zero"
                    );
                }
                push(Value::fromInt(a % b));
                break;
            }

            case Opcode::EQ: {
                Value b = pop(ln);
                Value a = pop(ln);
                if (a.type == Value::Type::STRING && b.type == Value::Type::STRING) {
                    push(Value::fromBool(a.strVal == b.strVal));
                } else if (a.type == Value::Type::BOOL && b.type == Value::Type::BOOL) {
                    push(Value::fromBool(a.boolVal == b.boolVal));
                } else if (a.type != Value::Type::STRING && b.type != Value::Type::STRING) {
                    int ia = (a.type == Value::Type::BOOL) ? (a.boolVal ? 1 : 0) : a.intVal;
                    int ib = (b.type == Value::Type::BOOL) ? (b.boolVal ? 1 : 0) : b.intVal;
                    push(Value::fromBool(ia == ib));
                } else {
                    push(Value::fromBool(false));
                }
                break;
            }

            case Opcode::NEQ: {
                Value b = pop(ln);
                Value a = pop(ln);
                if (a.type == Value::Type::STRING && b.type == Value::Type::STRING) {
                    push(Value::fromBool(a.strVal != b.strVal));
                } else if (a.type == Value::Type::BOOL && b.type == Value::Type::BOOL) {
                    push(Value::fromBool(a.boolVal != b.boolVal));
                } else if (a.type != Value::Type::STRING && b.type != Value::Type::STRING) {
                    int ia = (a.type == Value::Type::BOOL) ? (a.boolVal ? 1 : 0) : a.intVal;
                    int ib = (b.type == Value::Type::BOOL) ? (b.boolVal ? 1 : 0) : b.intVal;
                    push(Value::fromBool(ia != ib));
                } else {
                    push(Value::fromBool(true));
                }
                break;
            }

            case Opcode::LT: {
                int b = popInt(ln, "<");
                int a = popInt(ln, "<");
                push(Value::fromBool(a < b));
                break;
            }

            case Opcode::GT: {
                int b = popInt(ln, ">");
                int a = popInt(ln, ">");
                push(Value::fromBool(a > b));
                break;
            }

            case Opcode::LTE: {
                int b = popInt(ln, "<=");
                int a = popInt(ln, "<=");
                push(Value::fromBool(a <= b));
                break;
            }

            case Opcode::GTE: {
                int b = popInt(ln, ">=");
                int a = popInt(ln, ">=");
                push(Value::fromBool(a >= b));
                break;
            }

            case Opcode::AND: {
                Value b = pop(ln);
                Value a = pop(ln);
                push(Value::fromBool(a.isTruthy() && b.isTruthy()));
                break;
            }

            case Opcode::OR: {
                Value b = pop(ln);
                Value a = pop(ln);
                push(Value::fromBool(a.isTruthy() || b.isTruthy()));
                break;
            }

            case Opcode::NOT: {
                Value a = pop(ln);
                push(Value::fromBool(!a.isTruthy()));
                break;
            }

            case Opcode::PRINT:
                out << pop(ln).toString() << "\n";
                break;

            case Opcode::INPUT: {
                int val = 0;
                if (!outStream) {
                    std::cout << "Enter value: ";
                }
                if (!(in >> val)) {
                    throw std::runtime_error(
                        "Runtime Error [Line " + std::to_string(ln) + "]: Invalid numeric input"
                    );
                }
                variables[instr.operand] = Value::fromInt(val);
                break;
            }

            case Opcode::INPUT_LOCAL: {
                int val = 0;
                if (!outStream) {
                    std::cout << "Enter value: ";
                }
                if (!(in >> val)) {
                    throw std::runtime_error(
                        "Runtime Error [Line " + std::to_string(ln) + "]: Invalid numeric input"
                    );
                }
                callStack.back().locals[instr.operand] = Value::fromInt(val);
                break;
            }

            case Opcode::JUMP:
                ip = static_cast<size_t>(instr.operand);
                continue;

            case Opcode::JUMP_IF_FALSE:
                if (!pop(ln).isTruthy()) {
                    ip = static_cast<size_t>(instr.operand);
                    continue;
                }
                break;

            case Opcode::CALL: {
                if (callStack.size() >= MAX_CALL_DEPTH) {
                    throw std::runtime_error(
                        "Runtime Error [Line " + std::to_string(ln) + "]: Stack overflow (max recursion depth exceeded)"
                    );
                }
                const auto& fnInfo = bc.functions[instr.operand];
                CallFrame frame;
                frame.returnIp = ip + 1;
                frame.locals.assign(fnInfo.localCount, Value::fromInt(0));

                // Pop arguments in reverse order
                for (int i = fnInfo.arity - 1; i >= 0; i--) {
                    frame.locals[i] = pop(ln);
                }

                callStack.push_back(std::move(frame));
                stats.functionCalls++;
                ip = static_cast<size_t>(fnInfo.entryIp);
                continue;
            }

            case Opcode::RET: {
                Value retVal = pop(ln);
                if (callStack.empty()) {
                    throw std::runtime_error(
                        "Runtime Error [Line " + std::to_string(ln) + "]: Return with empty call stack"
                    );
                }
                size_t retIp = callStack.back().returnIp;
                callStack.pop_back();
                push(std::move(retVal));
                ip = retIp;
                continue;
            }

            case Opcode::HALT:
                return;
        }

        ip++;
    }
}
