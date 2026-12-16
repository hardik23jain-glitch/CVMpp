/**
 * CVM++ — Stack-Based Virtual Machine & Bytecode Compiler in C++17
 * Author: Hardik Jain
 */

#include "parser.h"
#include <stdexcept>

const Token& Parser::peek() const {
    return tokens[pos];
}

const Token& Parser::peekNext() const {
    if (pos + 1 < tokens.size()) return tokens[pos + 1];
    return tokens.back();
}

Token Parser::consume(TokenType expected, const std::string& context) {
    if (tokens[pos].type != expected) {
        std::string msg = "Syntax Error [Line " + std::to_string(tokens[pos].line) +
                          ", Col " + std::to_string(tokens[pos].column) + "]: Unexpected token '" +
                          tokens[pos].value + "'";
        if (!context.empty()) msg += " (" + context + ")";
        throw std::runtime_error(msg);
    }
    return tokens[pos++];
}

std::unique_ptr<ProgramNode> Parser::parse() {
    auto prog = std::make_unique<ProgramNode>();
    while (peek().type != TokenType::END_OF_FILE) {
        prog->statements.push_back(parseStatement());
    }
    return prog;
}

std::vector<NodePtr> Parser::parseBlock() {
    consume(TokenType::LBRACE, "expected '{'");
    std::vector<NodePtr> stmts;
    while (peek().type != TokenType::RBRACE && peek().type != TokenType::END_OF_FILE) {
        stmts.push_back(parseStatement());
    }
    consume(TokenType::RBRACE, "expected '}'");
    return stmts;
}

NodePtr Parser::parseStatement() {
    int ln = peek().line;

    // let x = expr; OR let x; (defaults to 0)
    if (peek().type == TokenType::LET) {
        consume(TokenType::LET);
        auto name = consume(TokenType::IDENTIFIER, "expected variable name after 'let'").value;
        NodePtr expr;
        if (peek().type == TokenType::ASSIGN) {
            consume(TokenType::ASSIGN);
            expr = parseExpr();
        } else {
            expr = std::make_unique<NumberNode>(0, ln);
        }
        consume(TokenType::SEMICOLON, "expected ';' after variable declaration");
        return std::make_unique<AssignNode>(name, std::move(expr), true, ln);
    }

    // fn name(param1, param2) { ... }
    if (peek().type == TokenType::FN) {
        consume(TokenType::FN);
        auto name = consume(TokenType::IDENTIFIER, "expected function name").value;
        consume(TokenType::LPAREN, "expected '(' after function name");
        std::vector<std::string> params;
        if (peek().type != TokenType::RPAREN) {
            params.push_back(consume(TokenType::IDENTIFIER, "expected parameter name").value);
            while (peek().type == TokenType::COMMA) {
                consume(TokenType::COMMA);
                params.push_back(consume(TokenType::IDENTIFIER, "expected parameter name").value);
            }
        }
        consume(TokenType::RPAREN, "expected ')' after parameters");
        auto body = parseBlock();
        return std::make_unique<FunctionNode>(name, std::move(params), std::move(body), ln);
    }

    // return expr;
    if (peek().type == TokenType::RETURN) {
        consume(TokenType::RETURN);
        NodePtr expr;
        if (peek().type != TokenType::SEMICOLON) {
            expr = parseExpr();
        } else {
            expr = std::make_unique<NumberNode>(0, ln);
        }
        consume(TokenType::SEMICOLON, "expected ';' after return statement");
        return std::make_unique<ReturnNode>(std::move(expr), ln);
    }

    // x = expr; (re-assignment)
    if (peek().type == TokenType::IDENTIFIER && peekNext().type == TokenType::ASSIGN) {
        auto name = consume(TokenType::IDENTIFIER).value;
        consume(TokenType::ASSIGN);
        auto expr = parseExpr();
        consume(TokenType::SEMICOLON, "expected ';' after assignment");
        return std::make_unique<AssignNode>(name, std::move(expr), false, ln);
    }

    // print(expr);
    if (peek().type == TokenType::PRINT) {
        consume(TokenType::PRINT);
        consume(TokenType::LPAREN, "expected '(' after 'print'");
        auto expr = parseExpr();
        consume(TokenType::RPAREN, "expected ')' after print argument");
        consume(TokenType::SEMICOLON, "expected ';' after print statement");
        return std::make_unique<PrintNode>(std::move(expr), ln);
    }

    // input(varName);
    if (peek().type == TokenType::INPUT) {
        consume(TokenType::INPUT);
        consume(TokenType::LPAREN, "expected '(' after 'input'");
        auto name = consume(TokenType::IDENTIFIER, "expected variable name in input()").value;
        consume(TokenType::RPAREN, "expected ')' after input variable");
        consume(TokenType::SEMICOLON, "expected ';' after input statement");
        return std::make_unique<InputNode>(name, ln);
    }

    // if (condition) { ... } else { ... }
    if (peek().type == TokenType::IF) {
        consume(TokenType::IF);
        consume(TokenType::LPAREN, "expected '(' after 'if'");
        auto cond = parseExpr();
        consume(TokenType::RPAREN, "expected ')' after if condition");
        auto node = std::make_unique<IfNode>(ln);
        node->condition = std::move(cond);
        node->thenBlock = parseBlock();
        if (peek().type == TokenType::ELSE) {
            consume(TokenType::ELSE);
            node->elseBlock = parseBlock();
        }
        return node;
    }

    // while (condition) { ... }
    if (peek().type == TokenType::WHILE) {
        consume(TokenType::WHILE);
        consume(TokenType::LPAREN, "expected '(' after 'while'");
        auto cond = parseExpr();
        consume(TokenType::RPAREN, "expected ')' after while condition");
        auto node = std::make_unique<WhileNode>(ln);
        node->condition = std::move(cond);
        node->body = parseBlock();
        return node;
    }

    throw std::runtime_error(
        "Syntax Error [Line " + std::to_string(peek().line) +
        ", Col " + std::to_string(peek().column) +
        "]: Unexpected statement starting with '" + peek().value + "'"
    );
}

// Proper operator precedence hierarchy:
// LogicalOr -> LogicalAnd -> Equality -> Comparison -> Term -> Factor -> Unary -> Primary

NodePtr Parser::parseExpr() {
    return parseLogicalOr();
}

NodePtr Parser::parseLogicalOr() {
    auto left = parseLogicalAnd();
    while (peek().type == TokenType::OR) {
        int ln = peek().line;
        auto op = tokens[pos++].value;
        auto right = parseLogicalAnd();
        left = std::make_unique<BinaryOpNode>(op, std::move(left), std::move(right), ln);
    }
    return left;
}

NodePtr Parser::parseLogicalAnd() {
    auto left = parseEquality();
    while (peek().type == TokenType::AND) {
        int ln = peek().line;
        auto op = tokens[pos++].value;
        auto right = parseEquality();
        left = std::make_unique<BinaryOpNode>(op, std::move(left), std::move(right), ln);
    }
    return left;
}

NodePtr Parser::parseEquality() {
    auto left = parseComparison();
    while (peek().type == TokenType::EQ || peek().type == TokenType::NEQ) {
        int ln = peek().line;
        auto op = tokens[pos++].value;
        auto right = parseComparison();
        left = std::make_unique<BinaryOpNode>(op, std::move(left), std::move(right), ln);
    }
    return left;
}

NodePtr Parser::parseComparison() {
    auto left = parseTerm();
    while (peek().type == TokenType::LT || peek().type == TokenType::GT ||
           peek().type == TokenType::LTE || peek().type == TokenType::GTE) {
        int ln = peek().line;
        auto op = tokens[pos++].value;
        auto right = parseTerm();
        left = std::make_unique<BinaryOpNode>(op, std::move(left), std::move(right), ln);
    }
    return left;
}

NodePtr Parser::parseTerm() {
    auto left = parseFactor();
    while (peek().type == TokenType::PLUS || peek().type == TokenType::MINUS) {
        int ln = peek().line;
        auto op = tokens[pos++].value;
        auto right = parseFactor();
        left = std::make_unique<BinaryOpNode>(op, std::move(left), std::move(right), ln);
    }
    return left;
}

NodePtr Parser::parseFactor() {
    auto left = parseUnary();
    while (peek().type == TokenType::STAR || peek().type == TokenType::SLASH ||
           peek().type == TokenType::MOD) {
        int ln = peek().line;
        auto op = tokens[pos++].value;
        auto right = parseUnary();
        left = std::make_unique<BinaryOpNode>(op, std::move(left), std::move(right), ln);
    }
    return left;
}

NodePtr Parser::parseUnary() {
    int ln = peek().line;
    if (peek().type == TokenType::MINUS) {
        pos++;
        auto operand = parseUnary();
        return std::make_unique<BinaryOpNode>(
            "-",
            std::make_unique<NumberNode>(0, ln),
            std::move(operand),
            ln
        );
    }
    if (peek().type == TokenType::PLUS) {
        pos++;
        return parseUnary();
    }
    if (peek().type == TokenType::NOT) {
        pos++;
        auto operand = parseUnary();
        return std::make_unique<UnaryOpNode>("!", std::move(operand), ln);
    }
    return parsePrimary();
}

NodePtr Parser::parsePrimary() {
    int ln = peek().line;

    if (peek().type == TokenType::NUMBER) {
        return std::make_unique<NumberNode>(std::stoi(tokens[pos++].value), ln);
    }

    if (peek().type == TokenType::STRING) {
        return std::make_unique<StringNode>(tokens[pos++].value, ln);
    }

    if (peek().type == TokenType::BOOL_TRUE) {
        pos++;
        return std::make_unique<BoolNode>(true, ln);
    }

    if (peek().type == TokenType::BOOL_FALSE) {
        pos++;
        return std::make_unique<BoolNode>(false, ln);
    }

    if (peek().type == TokenType::IDENTIFIER) {
        std::string name = tokens[pos++].value;
        // Function call: name(arg1, arg2, ...)
        if (peek().type == TokenType::LPAREN) {
            consume(TokenType::LPAREN);
            std::vector<NodePtr> args;
            if (peek().type != TokenType::RPAREN) {
                args.push_back(parseExpr());
                while (peek().type == TokenType::COMMA) {
                    consume(TokenType::COMMA);
                    args.push_back(parseExpr());
                }
            }
            consume(TokenType::RPAREN, "expected ')' after function arguments");
            return std::make_unique<CallNode>(name, std::move(args), ln);
        }
        return std::make_unique<VarNode>(name, ln);
    }

    if (peek().type == TokenType::LPAREN) {
        consume(TokenType::LPAREN);
        auto expr = parseExpr();
        consume(TokenType::RPAREN, "expected ')' after expression");
        return expr;
    }

    throw std::runtime_error(
        "Syntax Error [Line " + std::to_string(peek().line) +
        ", Col " + std::to_string(peek().column) +
        "]: Unexpected token in expression '" + peek().value + "'"
    );
}
