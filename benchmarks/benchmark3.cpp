#include <iostream>
#include <chrono>
#include <string>
#include "lexer.h"
#include "parser.h"
#include "compiler.h"
#include "vm.h"

// Generates a massive loop to stress the VM
std::string generateStressTest(int iterations) {
    std::string code = "let i = 0;\nlet count = " + std::to_string(iterations) + ";\nlet accumulator = 0;\n";
    code += "while (i < count) {\n";
    code += "    accumulator = accumulator + 2;\n";
    code += "    i = i + 1;\n";
    code += "}\n";
    return code;
}

int main() {
    int loopIterations = 10000000; // 10 Million iterations
    std::cout << "[Benchmark] Generating test script with " << loopIterations << " loop iterations...\n";
    std::string source = generateStressTest(loopIterations);

    // ─── 1. Profile Frontend (Lexing + Parsing + Compiling) ──────────────
    auto frontendStart = std::chrono::high_resolution_clock::now();

    Lexer lexer(source);
    auto tokens = lexer.tokenize();

    Parser parser(tokens);
    auto ast = parser.parse();

    Compiler compiler;
    Chunk chunk = compiler.compile(*ast);

    auto frontendEnd = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> frontendMs = frontendEnd - frontendStart;

    if (compiler.hadError() || parser.hadError() || lexer.hadError()) {
        std::cerr << "Compilation failed during benchmark!\n";
        return 1;
    }

    // ─── 2. Profile Backend (VM Execution) ───────────────────────────────
    VM vm;
    auto vmStart = std::chrono::high_resolution_clock::now();
    
    vm.execute(chunk);
    
    auto vmEnd = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> vmMs = vmEnd - vmStart;

    // ─── 3. Calculate Metrics ────────────────────────────────────────────
    auto parserStart = std::chrono::high_resolution_clock::now();

    Lexer lexer(source);
    auto tokens = lexer.tokenize(); // Phase 2: Lexing
    Parser parser(tokens);
    auto ast = parser.parse();      // Phase 3: Parsing

    auto parserEnd = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> parserMs = parserEnd - parserStart;

    // Calculate Parser Throughput
    double tokensPerMs = tokens.size() / parserMs.count();
    size_t totalNodes = ast->countNodes(); // Using our new helper

    std::cout << "\n=== PARSER METRICS ===\n";
    std::cout << "Tokens Processed:     " << tokens.size() << "\n";
    std::cout << "AST Nodes Created:    " << totalNodes << "\n";
    std::cout << "Parsing Time:         " << parserMs.count() << " ms\n";
    std::cout << "Parsing Throughput:   " << tokensPerMs << " tokens/ms\n";

    return 0;
}