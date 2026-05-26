#pragma once
#include "parser.hpp"
#include <sstream>
#include <unordered_map>
#include <string>

class Generator {
public:
    explicit Generator(NodeProgram program)
        : m_program(std::move(program)) {}

    std::string generate();

private:
    // Expression codegen — result lands in rax
    void gen_expr(const NodeExpr& expr);
    void gen_bin_expr(const NodeBinExpr& bin);

    // Statement codegen
    void gen_stmt(const NodeStmt& stmt);
    void gen_scope(const NodeStmtScope& scope);

    // Stack helpers
    void push(const std::string& reg);
    void pop(const std::string& reg);

    // Unique label generator
    std::string new_label();

    // Variable lookup: name → absolute byte depth below initial rsp at time of push
    struct Var { size_t stack_loc; };  // = m_stack_size*8 right after the variable's push
    std::unordered_map<std::string, Var> m_vars;
    size_t m_stack_size = 0;   // number of 8-byte slots currently pushed

    int m_label_count = 0;

    NodeProgram   m_program;
    std::stringstream m_output;
};
