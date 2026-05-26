#pragma once
#include "tokenization.hpp"
#include <memory>
#include <variant>
#include <vector>
#include <optional>

// ─── Expression Nodes ────────────────────────────────────────────────────────

struct NodeExprIntLit {
    Token token;
};

struct NodeExprIdent {
    Token token;
};

struct NodeBinExpr;

struct NodeExpr {
    std::variant<
        NodeExprIntLit,
        NodeExprIdent,
        std::shared_ptr<NodeBinExpr>
    > var;
};

enum class BinOp { add, sub, mul, div_, eq, neq, lt, gt, lte, gte };

struct NodeBinExpr {
    BinOp op;
    NodeExpr lhs;
    NodeExpr rhs;
};

// ─── Statement Nodes ─────────────────────────────────────────────────────────

struct NodeStmtExit {
    NodeExpr expr;
};

struct NodeStmtLet {
    Token ident;
    NodeExpr expr;
};

struct NodeStmt;

struct NodeStmtScope {
    std::vector<NodeStmt> stmts;
};

struct NodeStmtIf {
    NodeExpr condition;
    NodeStmtScope then_scope;
    std::optional<NodeStmtScope> else_scope;
};

struct NodeStmt {
    std::variant<
        NodeStmtExit,
        NodeStmtLet,
        NodeStmtIf,
        NodeStmtScope
    > var;
};

// ─── Program ─────────────────────────────────────────────────────────────────

struct NodeProgram {
    std::vector<NodeStmt> stmts;
};

// ─── Parser ──────────────────────────────────────────────────────────────────

class Parser {
public:
    explicit Parser(std::vector<Token> tokens)
        : m_tokens(std::move(tokens)) {}

    NodeProgram parse_program();

private:
    std::optional<NodeExpr>  parse_expr(int min_prec = 0);
    std::optional<NodeExpr>  parse_primary();
    std::optional<NodeStmt>  parse_stmt();
    NodeStmtScope            parse_scope();

    [[nodiscard]] std::optional<Token> peek(int ahead = 0) const;
    Token consume();
    Token expect(TokenType type);

    std::vector<Token> m_tokens;
    size_t m_index = 0;

    // Operator precedence
    static std::optional<int> bin_prec(TokenType type);
    static BinOp token_to_binop(TokenType type);
};
