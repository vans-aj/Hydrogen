#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib>

#include "tokenization.hpp"
#include "parser.hpp"
#include "generator.hpp"

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: hydro <input.hy>\n";
        return EXIT_FAILURE;
    }

    // ── Read source file ──────────────────────────────────────────────────────
    std::string contents;
    {
        std::fstream input(argv[1], std::ios::in);
        if (!input.is_open()) {
            std::cerr << "[Error] Cannot open file: " << argv[1] << "\n";
            return EXIT_FAILURE;
        }
        std::stringstream ss;
        ss << input.rdbuf();
        contents = ss.str();
    }

    // ── Tokenize ─────────────────────────────────────────────────────────────
    Tokenizer tokenizer(std::move(contents));
    std::vector<Token> tokens = tokenizer.tokenize();

    // ── Parse ─────────────────────────────────────────────────────────────────
    Parser parser(std::move(tokens));
    NodeProgram program = parser.parse_program();

    // ── Generate ─────────────────────────────────────────────────────────────
    Generator generator(std::move(program));
    std::string asm_code = generator.generate();

    // ── Write assembly ────────────────────────────────────────────────────────
    {
        std::fstream file("out.asm", std::ios::out);
        file << asm_code;
    }

    // ── Assemble & Link ───────────────────────────────────────────────────────
    if (system("nasm -f elf64 out.asm -o out.o") != 0) {
        std::cerr << "[Error] NASM assembly failed\n";
        return EXIT_FAILURE;
    }
    if (system("ld -o out out.o") != 0) {
        std::cerr << "[Error] Linking failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "[hydro] Compiled successfully → ./out\n";
    return EXIT_SUCCESS;
}
