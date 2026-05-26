#include "tokenization.hpp"
#include <cctype>

std::string token_type_to_str(TokenType type) {
    switch (type) {
        case TokenType::int_lit:     return "int_lit";
        case TokenType::ident:       return "ident";
        case TokenType::exit:        return "exit";
        case TokenType::let:         return "let";
        case TokenType::if_:         return "if";
        case TokenType::else_:       return "else";
        case TokenType::plus:        return "+";
        case TokenType::minus:       return "-";
        case TokenType::star:        return "*";
        case TokenType::slash:       return "/";
        case TokenType::eq:          return "=";
        case TokenType::eq_eq:       return "==";
        case TokenType::not_eq_:     return "!=";
        case TokenType::lt:          return "<";
        case TokenType::gt:          return ">";
        case TokenType::lt_eq:       return "<=";
        case TokenType::gt_eq:       return ">=";
        case TokenType::semi:        return ";";
        case TokenType::open_paren:  return "(";
        case TokenType::close_paren: return ")";
        case TokenType::open_curly:  return "{";
        case TokenType::close_curly: return "}";
        default:                     return "unknown";
    }
}

std::optional<char> Tokenizer::peek(int ahead) const {
    if (m_index + ahead >= m_src.length()) return {};
    return m_src.at(m_index + ahead);
}

char Tokenizer::consume() {
    char c = m_src.at(m_index++);
    if (c == '\n') m_line++;
    return c;
}

std::vector<Token> Tokenizer::tokenize() {
    std::string buf;
    std::vector<Token> tokens;

    while (peek().has_value()) {
        char c = peek().value();

        // Identifiers and keywords
        if (std::isalpha(c) || c == '_') {
            buf.push_back(consume());
            while (peek().has_value() && (std::isalnum(peek().value()) || peek().value() == '_')) {
                buf.push_back(consume());
            }

            if      (buf == "exit") tokens.push_back({.type = TokenType::exit,  .line = m_line});
            else if (buf == "let")  tokens.push_back({.type = TokenType::let,   .line = m_line});
            else if (buf == "if")   tokens.push_back({.type = TokenType::if_,   .line = m_line});
            else if (buf == "else") tokens.push_back({.type = TokenType::else_,  .line = m_line});
            else                    tokens.push_back({.type = TokenType::ident, .value = buf, .line = m_line});

            buf.clear();
            continue;
        }

        // Integer literals
        if (std::isdigit(c)) {
            buf.push_back(consume());
            while (peek().has_value() && std::isdigit(peek().value())) {
                buf.push_back(consume());
            }
            tokens.push_back({.type = TokenType::int_lit, .value = buf, .line = m_line});
            buf.clear();
            continue;
        }

        // Whitespace
        if (std::isspace(c)) {
            consume();
            continue;
        }

        // Comments
        if (c == '/' && peek(1).has_value() && peek(1).value() == '/') {
            while (peek().has_value() && peek().value() != '\n') consume();
            continue;
        }

        // Two-char operators
        if (c == '=' && peek(1).has_value() && peek(1).value() == '=') {
            consume(); consume();
            tokens.push_back({.type = TokenType::eq_eq, .line = m_line});
            continue;
        }
        if (c == '!' && peek(1).has_value() && peek(1).value() == '=') {
            consume(); consume();
            tokens.push_back({.type = TokenType::not_eq_, .line = m_line});
            continue;
        }
        if (c == '<' && peek(1).has_value() && peek(1).value() == '=') {
            consume(); consume();
            tokens.push_back({.type = TokenType::lt_eq, .line = m_line});
            continue;
        }
        if (c == '>' && peek(1).has_value() && peek(1).value() == '=') {
            consume(); consume();
            tokens.push_back({.type = TokenType::gt_eq, .line = m_line});
            continue;
        }

        // Single-char tokens
        switch (c) {
            case '+': consume(); tokens.push_back({.type = TokenType::plus,        .line = m_line}); break;
            case '-': consume(); tokens.push_back({.type = TokenType::minus,       .line = m_line}); break;
            case '*': consume(); tokens.push_back({.type = TokenType::star,        .line = m_line}); break;
            case '/': consume(); tokens.push_back({.type = TokenType::slash,       .line = m_line}); break;
            case '=': consume(); tokens.push_back({.type = TokenType::eq,          .line = m_line}); break;
            case '<': consume(); tokens.push_back({.type = TokenType::lt,          .line = m_line}); break;
            case '>': consume(); tokens.push_back({.type = TokenType::gt,          .line = m_line}); break;
            case ';': consume(); tokens.push_back({.type = TokenType::semi,        .line = m_line}); break;
            case '(': consume(); tokens.push_back({.type = TokenType::open_paren,  .line = m_line}); break;
            case ')': consume(); tokens.push_back({.type = TokenType::close_paren, .line = m_line}); break;
            case '{': consume(); tokens.push_back({.type = TokenType::open_curly,  .line = m_line}); break;
            case '}': consume(); tokens.push_back({.type = TokenType::close_curly, .line = m_line}); break;
            default:
                std::cerr << "[Tokenizer] Unknown character '" << c << "' at line " << m_line << "\n";
                exit(EXIT_FAILURE);
        }
    }

    return tokens;
}
