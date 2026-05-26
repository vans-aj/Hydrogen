#include "parser.hpp"
#include <iostream>

// ─── Helpers ─────────────────────────────────────────────────────────────────

std::optional<Token> Parser::peek(int ahead) const {
    if (m_index + ahead >= m_tokens.size()) return {};
    return m_tokens.at(m_index + ahead);
}

Token Parser::consume() {
    return m_tokens.at(m_index++);
}

Token Parser::expect(TokenType type) {
    auto t = peek();
    if (!t.has_value() || t->type != type) {
        std::cerr << "[Parser] Expected '" << token_type_to_str(type) << "'";
        if (t.has_value())
            std::cerr << " but got '" << token_type_to_str(t->type) << "' at line " << t->line;
        std::cerr << "\n";
        exit(EXIT_FAILURE);
    }
    return consume();
}

std::optional<int> Parser::bin_prec(TokenType type) {
    switch (type) {
        case TokenType::eq_eq:
        case TokenType::not_eq_:
        case TokenType::lt:
        case TokenType::gt:
        case TokenType::lt_eq:
        case TokenType::gt_eq:   return 1;
        case TokenType::plus:
        case TokenType::minus:   return 2;
        case TokenType::star:
        case TokenType::slash:   return 3;
        default:                 return {};
    }
}

BinOp Parser::token_to_binop(TokenType type) {
    switch (type) {
        case TokenType::plus:    return BinOp::add;
        case TokenType::minus:   return BinOp::sub;
        case TokenType::star:    return BinOp::mul;
        case TokenType::slash:   return BinOp::div_;
        case TokenType::eq_eq:   return BinOp::eq;
        case TokenType::not_eq_: return BinOp::neq;
        case TokenType::lt:      return BinOp::lt;
        case TokenType::gt:      return BinOp::gt;
        case TokenType::lt_eq:   return BinOp::lte;
        case TokenType::gt_eq:   return BinOp::gte;
        default:
            std::cerr << "[Parser] Not a binary operator\n";
            exit(EXIT_FAILURE);
    }
}

// ─── Expression Parsing (Pratt / precedence climbing) ────────────────────────

std::optional<NodeExpr> Parser::parse_primary() {
    auto t = peek();
    if (!t.has_value()) return {};

    // Parenthesised expression
    if (t->type == TokenType::open_paren) {
        consume(); // (
        auto inner = parse_expr();
        if (!inner.has_value()) {
            std::cerr << "[Parser] Expected expression inside parentheses\n";
            exit(EXIT_FAILURE);
        }
        expect(TokenType::close_paren);
        return inner;
    }

    // Integer literal
    if (t->type == TokenType::int_lit) {
        consume();
        return NodeExpr{.var = NodeExprIntLit{.token = t.value()}};
    }

    // Identifier
    if (t->type == TokenType::ident) {
        consume();
        return NodeExpr{.var = NodeExprIdent{.token = t.value()}};
    }

    return {};
}

std::optional<NodeExpr> Parser::parse_expr(int min_prec) {
    auto lhs_opt = parse_primary();
    if (!lhs_opt.has_value()) return {};
    NodeExpr lhs = lhs_opt.value();

    while (true) {
        auto op_tok = peek();
        if (!op_tok.has_value()) break;

        auto prec = bin_prec(op_tok->type);
        if (!prec.has_value() || prec.value() < min_prec) break;

        consume(); // eat the operator
        BinOp op = token_to_binop(op_tok->type);

        auto rhs_opt = parse_expr(prec.value() + 1);
        if (!rhs_opt.has_value()) {
            std::cerr << "[Parser] Expected right-hand expression at line " << op_tok->line << "\n";
            exit(EXIT_FAILURE);
        }

        auto bin = std::make_shared<NodeBinExpr>();
        bin->op  = op;
        bin->lhs = lhs;
        bin->rhs = rhs_opt.value();
        lhs = NodeExpr{.var = bin};
    }

    return lhs;
}

// ─── Statement Parsing ───────────────────────────────────────────────────────

NodeStmtScope Parser::parse_scope() {
    expect(TokenType::open_curly);
    NodeStmtScope scope;
    while (peek().has_value() && peek()->type != TokenType::close_curly) {
        auto s = parse_stmt();
        if (!s.has_value()) break;
        scope.stmts.push_back(s.value());
    }
    expect(TokenType::close_curly);
    return scope;
}

std::optional<NodeStmt> Parser::parse_stmt() {
    auto t = peek();
    if (!t.has_value()) return {};

    // exit(expr);
    if (t->type == TokenType::exit) {
        consume();
        expect(TokenType::open_paren);
        auto expr = parse_expr();
        if (!expr.has_value()) {
            std::cerr << "[Parser] Expected expression in exit()\n";
            exit(EXIT_FAILURE);
        }
        expect(TokenType::close_paren);
        expect(TokenType::semi);
        return NodeStmt{.var = NodeStmtExit{.expr = expr.value()}};
    }

    // let ident = expr;
    if (t->type == TokenType::let) {
        consume();
        Token ident = expect(TokenType::ident);
        expect(TokenType::eq);
        auto expr = parse_expr();
        if (!expr.has_value()) {
            std::cerr << "[Parser] Expected expression in let\n";
            exit(EXIT_FAILURE);
        }
        expect(TokenType::semi);
        return NodeStmt{.var = NodeStmtLet{.ident = ident, .expr = expr.value()}};
    }

    // if (expr) { ... } [else { ... }]
    if (t->type == TokenType::if_) {
        consume();
        expect(TokenType::open_paren);
        auto cond = parse_expr();
        if (!cond.has_value()) {
            std::cerr << "[Parser] Expected condition in if\n";
            exit(EXIT_FAILURE);
        }
        expect(TokenType::close_paren);
        NodeStmtScope then_scope = parse_scope();

        std::optional<NodeStmtScope> else_scope;
        if (peek().has_value() && peek()->type == TokenType::else_) {
            consume();
            else_scope = parse_scope();
        }

        return NodeStmt{.var = NodeStmtIf{
            .condition  = cond.value(),
            .then_scope = then_scope,
            .else_scope = else_scope
        }};
    }

    // Bare scope block
    if (t->type == TokenType::open_curly) {
        return NodeStmt{.var = parse_scope()};
    }

    std::cerr << "[Parser] Unexpected token '" << token_type_to_str(t->type) << "' at line " << t->line << "\n";
    exit(EXIT_FAILURE);
}

// ─── Program ─────────────────────────────────────────────────────────────────

NodeProgram Parser::parse_program() {
    NodeProgram prog;
    while (peek().has_value()) {
        auto s = parse_stmt();
        if (s.has_value()) prog.stmts.push_back(s.value());
    }
    return prog;
}
