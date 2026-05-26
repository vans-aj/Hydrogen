#pragma once
#include <string>
#include <vector>
#include <optional>
#include <iostream>

enum class TokenType {
    // Literals & Identifiers
    int_lit,
    ident,

    // Keywords
    exit,
    let,
    if_,
    else_,

    // Operators
    plus,
    minus,
    star,
    slash,
    eq,        // =
    eq_eq,     // ==
    not_eq_,   // !=
    lt,        // <
    gt,        // >
    lt_eq,     // <=
    gt_eq,     // >=

    // Delimiters
    semi,
    open_paren,
    close_paren,
    open_curly,
    close_curly,
};

std::string token_type_to_str(TokenType type);

struct Token {
    TokenType type;
    std::optional<std::string> value {};
    int line = 0;
};

class Tokenizer {
public:
    explicit Tokenizer(std::string src)
        : m_src(std::move(src)) {}

    std::vector<Token> tokenize();

private:
    [[nodiscard]] std::optional<char> peek(int ahead = 0) const;
    char consume();

    const std::string m_src;
    size_t m_index = 0;
    int m_line = 1;
};
