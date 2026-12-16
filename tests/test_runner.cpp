/**
 * CVM++ Automated Unit & Integration Test Suite
 * Author: Hardik Jain
 */

#include <cassert>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "compiler.h"
#include "lexer.h"
#include "parser.h"
#include "vm.h"

std::string executeToString(const std::string& src, const std::string& stdinData = "") {
    auto tokens = tokenize(src);
    Parser parser(tokens);
    auto ast = parser.parse();
    Compiler compiler;
    auto bc = compiler.compile(ast.get());

    std::ostringstream out;
    std::istringstream in(stdinData);
    VM vm;
    vm.execute(bc, &out, &in);
    return out.str();
}

int main(int argc, char* argv[]) {
    int passed = 0;
    auto check = [&](const std::string& name, bool cond) {
        if (!cond) {
            std::cerr << "[FAIL] " << name << "\n";
            std::exit(1);
        }
        std::cout << "[PASS] " << name << "\n";
        passed++;
    };

    // 1. Operator precedence (* before +)
    check("Operator Precedence",
          executeToString("print(2 + 3 * 4); print((2 + 3) * 4);") == "14\n20\n");

    // 2. Strings and boolean logic
    check("Strings and Booleans",
          executeToString("print(\"Hello World\"); print(true && !false); print(10 >= 10);") ==
          "Hello World\ntrue\ntrue\n");

    // 3. Control flow (if / else / while)
    check("Control Flow (if/else & while)",
          executeToString(
              "let sum = 0; let i = 1; "
              "while (i <= 5) { if (i % 2 == 1) { sum = sum + i; } i = i + 1; } "
              "print(sum);"
          ) == "9\n");

    // 4. Functions, call stack, and recursion
    check("Recursive Functions & Call Frames",
          executeToString(
              "fn fact(n) { if (n <= 1) { return 1; } return n * fact(n - 1); } "
              "print(fact(6));"
          ) == "720\n");

    // 5. Interactive input simulation
    check("Input & Calculator Operations",
          executeToString(
              "let a; let b; input(a); input(b); print(a + b); print(a * b);",
              "12 5"
          ) == "17\n60\n");

    // 6. Error reporting with line numbers (Division by zero)
    bool divZeroCaught = false;
    try {
        executeToString("let x = 10;\nprint(x / 0);");
    } catch (const std::exception& e) {
        std::string msg = e.what();
        divZeroCaught = (msg.find("Line 2") != std::string::npos &&
                         msg.find("Division by zero") != std::string::npos);
    }
    check("Runtime Error Reporting with Line Number", divZeroCaught);

    // 7. Syntax error reporting with line/column
    bool syntaxErrCaught = false;
    try {
        executeToString("let a = 5;\nlet b = ;");
    } catch (const std::exception& e) {
        std::string msg = e.what();
        syntaxErrCaught = (msg.find("Line 2") != std::string::npos);
    }
    check("Syntax Error Reporting with Line Number", syntaxErrCaught);

    // 8. Script files integration check if scripts dir passed
    if (argc > 1) {
        std::string scriptsDir = argv[1];
        std::ifstream f(scriptsDir + "/fibonacci.cvm");
        if (f.is_open()) {
            std::stringstream ss;
            ss << f.rdbuf();
            std::string fibOut = executeToString(ss.str());
            check("scripts/fibonacci.cvm Integration",
                  fibOut == "Recursive fib(15):\n610\nIterative fib(15):\n610\n");
        }
    }

    std::cout << "\nAll " << passed << " tests passed successfully!\n";
    return 0;
}
