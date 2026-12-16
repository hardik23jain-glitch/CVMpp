/**
 * CVM++ — Stack-Based Virtual Machine & Bytecode Compiler in C++17
 * Author: Hardik Jain
 */

#pragma once
#include <string>
#include <vector>

enum class TokenType {
    // Literals
    NUMBER,
    STRING,
    BOOL_TRUE,
    BOOL_FALSE,

    // Identifiers and Keywords
    IDENTIFIER,
    LET,
    IF,
    ELSE,
    WHILE,
    FN,
    RETURN,
    PRINT,
    INPUT,

    // Arithmetic Operators
    PLUS,
    MINUS,
    STAR,
    SLASH,
    MOD,

    // Comparison & Logical Operators
    EQ,
    NEQ,
    LT,
    GT,
    LTE,
    GTE,
    AND,
    OR,
    NOT,

    // Symbols
    ASSIGN,
    SEMICOLON,
    COMMA,
    LPAREN,
    RPAREN,
    LBRACE,
    RBRACE,

    // Special marker for end of file
    END_OF_FILE
};

struct Token {
    TokenType type;
    std::string value;
    int line = 1;
    int column = 1;
};

std::vector<Token> tokenize(const std::string& source);
