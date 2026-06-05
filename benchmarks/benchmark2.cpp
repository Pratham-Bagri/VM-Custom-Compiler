#include <iostream>
#include <chrono>
#include <string>
#include "lexer.h"
#include "parser.h"
#include "compiler.h"
#include "vm.h"

// Generates a massive loop to stress the VM
std::string generateStressTest() {
    // Calculates prime numbers up to 5,000 using nested loops, division, and branching.
    std::string code = R"(
        let max = 5000;
        let i = 2;
        let primes_found = 0;

        while (i < max) {
            let j = 2;
            let is_prime = 1;

            while (j < i) {
                // Simulate Modulo: i % j == i - (i / j) * j
                let quotient = i / j;
                let remainder = i - (quotient * j);

                if (remainder == 0) {
                    is_prime = 0;
                    j = i; // Break early
                } else {
                    j = j + 1;
                }
            }

            if (is_prime == 1) {
                primes_found = primes_found + 1;
            }
            
            i = i + 1;
        }
    )";
    return code;
}

int main() {
    std::cout << "[Benchmark] Generating test script \n";
    std::string source = generateStressTest();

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
    double vmSeconds = vmMs.count() / 1000.0;
    uint64_t ops = vm.getInstructionCount();
    double mips = (ops / vmSeconds) / 1000000.0;

    std::cout << "\n=== PERFORMANCE METRICS ===\n";
    std::cout << "Frontend (Lex/Parse/Compile): " << frontendMs.count() << " ms\n";
    std::cout << "Tokens Generated:             " << tokens.size() << "\n";
    std::cout << "Bytecode Size:                " << chunk.code.size() << " bytes\n";
    std::cout << "--------------------------------\n";
    std::cout << "Backend (VM Execution):       " << vmMs.count() << " ms\n";
    std::cout << "Total Instructions Executed:  " << ops << "\n";
    std::cout << "VM Throughput:                " << mips << " MIPS\n";
    std::cout << "================================\n";

    return 0;
}