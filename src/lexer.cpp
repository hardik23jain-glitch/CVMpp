/**
 * CVM++ — Stack-Based Virtual Machine & Bytecode Compiler in C++17
 * Author: Hardik Jain
 */

#include "lexer.h"
#include <cctype>
#include <stdexcept>

std::vector<Token> tokenize(const std::string& src) {
    std::vector<Token> tokens;
    size_t i = 0;
    int line = 1;
    int col = 1;

    auto advance = [&]() -> char {
        char c = src[i++];
        if (c == '\n') {
            line++;
            col = 1;
        } else {
            col++;
        }
        return c;
    };

    while (i < src.size()) {
        // Skip whitespace
        if (std::isspace(static_cast<unsigned char>(src[i]))) {
            advance();
            continue;
        }

        // Skip single-line comments (// ...)
        if (src[i] == '/' && i + 1 < src.size() && src[i + 1] == '/') {
            while (i < src.size() && src[i] != '\n') {
                advance();
            }
            continue;
        }

        int tokLine = line;
        int tokCol = col;

        // String literals: "..."
        if (src[i] == '"') {
            advance(); // consume opening quote
            std::string strVal;
            bool closed = false;
            while (i < src.size()) {
                char c = advance();
                if (c == '"') {
                    closed = true;
                    break;
                }
                if (c == '\\' && i < src.size()) {
                    char next = advance();
                    if (next == 'n') strVal += '\n';
                    else if (next == 't') strVal += '\t';
                    else if (next == '"') strVal += '"';
                    else if (next == '\\') strVal += '\\';
                    else strVal += next;
                } else {
                    strVal += c;
                }
            }
            if (!closed) {
                throw std::runtime_error(
                    "Lexer Error [Line " + std::to_string(tokLine) +
                    ", Col " + std::to_string(tokCol) + "]: Unterminated string literal"
                );
            }
            tokens.push_back({TokenType::STRING, strVal, tokLine, tokCol});
            continue;
        }

        // Numbers
        if (std::isdigit(static_cast<unsigned char>(src[i]))) {
            std::string num;
            while (i < src.size() && std::isdigit(static_cast<unsigned char>(src[i]))) {
                num += advance();
            }
            tokens.push_back({TokenType::NUMBER, num, tokLine, tokCol});
            continue;
        }

        // Identifiers and Keywords
        if (std::isalpha(static_cast<unsigned char>(src[i])) || src[i] == '_') {
            std::string word;
            while (i < src.size() && (std::isalnum(static_cast<unsigned char>(src[i])) || src[i] == '_')) {
                word += advance();
            }

            if      (word == "let")    tokens.push_back({TokenType::LET,        word, tokLine, tokCol});
            else if (word == "if")     tokens.push_back({TokenType::IF,         word, tokLine, tokCol});
            else if (word == "else")   tokens.push_back({TokenType::ELSE,       word, tokLine, tokCol});
            else if (word == "while")  tokens.push_back({TokenType::WHILE,      word, tokLine, tokCol});
            else if (word == "fn")     tokens.push_back({TokenType::FN,         word, tokLine, tokCol});
            else if (word == "return") tokens.push_back({TokenType::RETURN,     word, tokLine, tokCol});
            else if (word == "print")  tokens.push_back({TokenType::PRINT,      word, tokLine, tokCol});
            else if (word == "input")  tokens.push_back({TokenType::INPUT,      word, tokLine, tokCol});
            else if (word == "true")   tokens.push_back({TokenType::BOOL_TRUE,  word, tokLine, tokCol});
            else if (word == "false")  tokens.push_back({TokenType::BOOL_FALSE, word, tokLine, tokCol});
            else                       tokens.push_back({TokenType::IDENTIFIER, word, tokLine, tokCol});
            continue;
        }

        // Operators and punctuation
        char c = advance();
        switch (c) {
            case '+': tokens.push_back({TokenType::PLUS,      "+", tokLine, tokCol}); break;
            case '-': tokens.push_back({TokenType::MINUS,     "-", tokLine, tokCol}); break;
            case '*': tokens.push_back({TokenType::STAR,      "*", tokLine, tokCol}); break;
            case '/': tokens.push_back({TokenType::SLASH,     "/", tokLine, tokCol}); break;
            case '%': tokens.push_back({TokenType::MOD,       "%", tokLine, tokCol}); break;
            case ';': tokens.push_back({TokenType::SEMICOLON, ";", tokLine, tokCol}); break;
            case ',': tokens.push_back({TokenType::COMMA,     ",", tokLine, tokCol}); break;
            case '(': tokens.push_back({TokenType::LPAREN,    "(", tokLine, tokCol}); break;
            case ')': tokens.push_back({TokenType::RPAREN,    ")", tokLine, tokCol}); break;
            case '{': tokens.push_back({TokenType::LBRACE,    "{", tokLine, tokCol}); break;
            case '}': tokens.push_back({TokenType::RBRACE,    "}", tokLine, tokCol}); break;

            case '=':
                if (i < src.size() && src[i] == '=') {
                    advance();
                    tokens.push_back({TokenType::EQ, "==", tokLine, tokCol});
                } else {
                    tokens.push_back({TokenType::ASSIGN, "=", tokLine, tokCol});
                }
                break;

            case '!':
                if (i < src.size() && src[i] == '=') {
                    advance();
                    tokens.push_back({TokenType::NEQ, "!=", tokLine, tokCol});
                } else {
                    tokens.push_back({TokenType::NOT, "!", tokLine, tokCol});
                }
                break;

            case '<':
                if (i < src.size() && src[i] == '=') {
                    advance();
                    tokens.push_back({TokenType::LTE, "<=", tokLine, tokCol});
                } else {
                    tokens.push_back({TokenType::LT, "<", tokLine, tokCol});
                }
                break;

            case '>':
                if (i < src.size() && src[i] == '=') {
                    advance();
                    tokens.push_back({TokenType::GTE, ">=", tokLine, tokCol});
                } else {
                    tokens.push_back({TokenType::GT, ">", tokLine, tokCol});
                }
                break;

            case '&':
                if (i < src.size() && src[i] == '&') {
                    advance();
                    tokens.push_back({TokenType::AND, "&&", tokLine, tokCol});
                } else {
                    throw std::runtime_error(
                        "Lexer Error [Line " + std::to_string(tokLine) +
                        ", Col " + std::to_string(tokCol) + "]: Unexpected character '&'"
                    );
                }
                break;

            case '|':
                if (i < src.size() && src[i] == '|') {
                    advance();
                    tokens.push_back({TokenType::OR, "||", tokLine, tokCol});
                } else {
                    throw std::runtime_error(
                        "Lexer Error [Line " + std::to_string(tokLine) +
                        ", Col " + std::to_string(tokCol) + "]: Unexpected character '|'"
                    );
                }
                break;

            default:
                throw std::runtime_error(
                    "Lexer Error [Line " + std::to_string(tokLine) +
                    ", Col " + std::to_string(tokCol) + "]: Unknown character '" + std::string(1, c) + "'"
                );
        }
    }

    tokens.push_back({TokenType::END_OF_FILE, "", line, col});
    return tokens;
}
