/**
 * CVM++ — Stack-Based Virtual Machine & Bytecode Compiler in C++17
 * Author: Hardik Jain
 */

#pragma once
#include "lexer.h"
#include <memory>
#include <string>
#include <vector>

struct ASTNode {
    int line = 1;
    explicit ASTNode(int ln = 1) : line(ln) {}
    virtual ~ASTNode() = default;
};
using NodePtr = std::unique_ptr<ASTNode>;

struct NumberNode : ASTNode {
    int value;
    NumberNode(int v, int ln = 1) : ASTNode(ln), value(v) {}
};

struct StringNode : ASTNode {
    std::string value;
    StringNode(std::string v, int ln = 1) : ASTNode(ln), value(std::move(v)) {}
};

struct BoolNode : ASTNode {
    bool value;
    BoolNode(bool v, int ln = 1) : ASTNode(ln), value(v) {}
};

struct VarNode : ASTNode {
    std::string name;
    VarNode(std::string n, int ln = 1) : ASTNode(ln), name(std::move(n)) {}
};

struct BinaryOpNode : ASTNode {
    std::string op;
    NodePtr left, right;
    BinaryOpNode(std::string o, NodePtr l, NodePtr r, int ln = 1)
        : ASTNode(ln), op(std::move(o)), left(std::move(l)), right(std::move(r)) {}
};

struct UnaryOpNode : ASTNode {
    std::string op;
    NodePtr operand;
    UnaryOpNode(std::string o, NodePtr expr, int ln = 1)
        : ASTNode(ln), op(std::move(o)), operand(std::move(expr)) {}
};

struct CallNode : ASTNode {
    std::string callee;
    std::vector<NodePtr> args;
    CallNode(std::string c, std::vector<NodePtr> a, int ln = 1)
        : ASTNode(ln), callee(std::move(c)), args(std::move(a)) {}
};

struct AssignNode : ASTNode {
    std::string name;
    NodePtr expr;
    bool isDeclaration;
    AssignNode(std::string n, NodePtr e, bool isDecl = true, int ln = 1)
        : ASTNode(ln), name(std::move(n)), expr(std::move(e)), isDeclaration(isDecl) {}
};

struct PrintNode : ASTNode {
    NodePtr expr;
    PrintNode(NodePtr e, int ln = 1) : ASTNode(ln), expr(std::move(e)) {}
};

struct InputNode : ASTNode {
    std::string varName;
    InputNode(std::string n, int ln = 1) : ASTNode(ln), varName(std::move(n)) {}
};

struct IfNode : ASTNode {
    NodePtr condition;
    std::vector<NodePtr> thenBlock;
    std::vector<NodePtr> elseBlock;
    explicit IfNode(int ln = 1) : ASTNode(ln) {}
};

struct WhileNode : ASTNode {
    NodePtr condition;
    std::vector<NodePtr> body;
    explicit WhileNode(int ln = 1) : ASTNode(ln) {}
};

struct FunctionNode : ASTNode {
    std::string name;
    std::vector<std::string> params;
    std::vector<NodePtr> body;
    FunctionNode(std::string n, std::vector<std::string> p, std::vector<NodePtr> b, int ln = 1)
        : ASTNode(ln), name(std::move(n)), params(std::move(p)), body(std::move(b)) {}
};

struct ReturnNode : ASTNode {
    NodePtr expr;
    ReturnNode(NodePtr e, int ln = 1) : ASTNode(ln), expr(std::move(e)) {}
};

struct ProgramNode : ASTNode {
    std::vector<NodePtr> statements;
};

class Parser {
    std::vector<Token> tokens;
    size_t pos = 0;

    const Token& peek() const;
    const Token& peekNext() const;
    Token consume(TokenType expected, const std::string& context = "");

    NodePtr parseStatement();
    NodePtr parseExpr();
    NodePtr parseLogicalOr();
    NodePtr parseLogicalAnd();
    NodePtr parseEquality();
    NodePtr parseComparison();
    NodePtr parseTerm();
    NodePtr parseFactor();
    NodePtr parseUnary();
    NodePtr parsePrimary();
    std::vector<NodePtr> parseBlock();

public:
    explicit Parser(std::vector<Token> t) : tokens(std::move(t)) {}
    std::unique_ptr<ProgramNode> parse();
};
