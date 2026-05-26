#include "generator.hpp"
#include <iostream>


void Generator::push(const std::string& reg) {
    m_output << "    push " << reg << "\n";
    m_stack_size++;
}

void Generator::pop(const std::string& reg) {
    m_output << "    pop " << reg << "\n";
    m_stack_size--;
}

std::string Generator::new_label() {
    return ".L" + std::to_string(m_label_count++);
}

// ─── Expression Codegen ──────────────────────────────────────────────────────

void Generator::gen_expr(const NodeExpr& expr) {
    struct Visitor {
        Generator& g;

        void operator()(const NodeExprIntLit& lit) {
            g.m_output << "    mov rax, " << lit.token.value.value() << "\n";
        }

        void operator()(const NodeExprIdent& id) {
            auto it = g.m_vars.find(id.token.value.value());
            if (it == g.m_vars.end()) {
                std::cerr << "[Generator] Undefined variable '"
                          << id.token.value.value()
                          << "' at line " << id.token.line << "\n";
                exit(EXIT_FAILURE);
            }
            // var.stack_loc = m_stack_size*8 at the time of the variable's push.
            // Current rsp is (m_stack_size*8) bytes below the initial rsp.
            // So var is at [rsp + (current_stack_bytes - var_stack_bytes)].
            size_t rsp_offset = g.m_stack_size * 8 - it->second.stack_loc;
            g.m_output << "    mov rax, [rsp + " << rsp_offset << "]\n";
        }

        void operator()(const std::shared_ptr<NodeBinExpr>& bin) {
            g.gen_bin_expr(*bin);
        }
    };
    std::visit(Visitor{*this}, expr.var);
}

void Generator::gen_bin_expr(const NodeBinExpr& bin) {
    gen_expr(bin.lhs);
    push("rax");            // save lhs; this increments m_stack_size
    gen_expr(bin.rhs);      // rhs uses updated m_stack_size → correct offsets
    pop("rbx");             // rbx = lhs, rax = rhs

    switch (bin.op) {
        case BinOp::add:
            m_output << "    add rbx, rax\n";
            m_output << "    mov rax, rbx\n";
            break;
        case BinOp::sub:
            m_output << "    sub rbx, rax\n";
            m_output << "    mov rax, rbx\n";
            break;
        case BinOp::mul:
            m_output << "    imul rbx, rax\n";
            m_output << "    mov rax, rbx\n";
            break;
        case BinOp::div_:
            m_output << "    xchg rax, rbx\n";   // rax=lhs, rbx=rhs
            m_output << "    cqo\n";
            m_output << "    idiv rbx\n";
            break;
        case BinOp::eq:
        case BinOp::neq:
        case BinOp::lt:
        case BinOp::gt:
        case BinOp::lte:
        case BinOp::gte: {
            m_output << "    cmp rbx, rax\n";
            m_output << "    mov rax, 0\n";    // zero without touching flags (xor would clobber them)
            std::string setcc;
            switch (bin.op) {
                case BinOp::eq:  setcc = "sete";  break;
                case BinOp::neq: setcc = "setne"; break;
                case BinOp::lt:  setcc = "setl";  break;
                case BinOp::gt:  setcc = "setg";  break;
                case BinOp::lte: setcc = "setle"; break;
                case BinOp::gte: setcc = "setge"; break;
                default: break;
            }
            m_output << "    " << setcc << " al\n";
            break;
        }
    }
}

// ─── Statement Codegen ───────────────────────────────────────────────────────

void Generator::gen_scope(const NodeStmtScope& scope) {
    size_t stack_before = m_stack_size;
    auto   vars_before  = m_vars;

    for (const auto& stmt : scope.stmts) {
        gen_stmt(stmt);
    }

    size_t to_pop = m_stack_size - stack_before;
    if (to_pop > 0) {
        m_output << "    add rsp, " << to_pop * 8 << "    ; end scope\n";
        m_stack_size -= to_pop;
    }

    m_vars = vars_before;
}

void Generator::gen_stmt(const NodeStmt& stmt) {
    struct Visitor {
        Generator& g;

        void operator()(const NodeStmtExit& s) {
            g.gen_expr(s.expr);
            g.m_output << "    mov rdi, rax\n";
            g.m_output << "    mov rax, 60\n";
            g.m_output << "    syscall\n";
        }

        void operator()(const NodeStmtLet& s) {
            std::string name = s.ident.value.value();
            if (g.m_vars.count(name)) {
                std::cerr << "[Generator] Variable '" << name << "' already declared\n";
                exit(EXIT_FAILURE);
            }
            g.gen_expr(s.expr);
            g.push("rax");
            // Record byte offset = current stack depth in bytes (after push)
            g.m_vars[name] = Var{.stack_loc = g.m_stack_size * 8};
        }

        void operator()(const NodeStmtIf& s) {
            g.gen_expr(s.condition);
            g.m_output << "    test rax, rax\n";

            std::string else_lbl = g.new_label();
            std::string end_lbl  = g.new_label();

            g.m_output << "    jz " << else_lbl << "\n";
            g.gen_scope(s.then_scope);
            g.m_output << "    jmp " << end_lbl << "\n";

            g.m_output << else_lbl << ":\n";
            if (s.else_scope.has_value()) {
                g.gen_scope(s.else_scope.value());
            }
            g.m_output << end_lbl << ":\n";
        }

        void operator()(const NodeStmtScope& s) {
            g.gen_scope(s);
        }
    };
    std::visit(Visitor{*this}, stmt.var);
}

// ─── Top-level ───────────────────────────────────────────────────────────────

std::string Generator::generate() {
    m_output << "global _start\n_start:\n";

    for (const auto& stmt : m_program.stmts) {
        gen_stmt(stmt);
    }

    // Implicit exit(0)
    m_output << "    mov rax, 60\n";
    m_output << "    xor rdi, rdi\n";
    m_output << "    syscall\n";

    return m_output.str();
}
