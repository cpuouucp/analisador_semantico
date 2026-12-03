#include <cstdio>
#include <iostream>
#include <string>
#include "ast.h"
#include "error_handler.h"
#include "semantic_analyzer.h"
#include "symbol_table.h"

extern FILE* yyin;
extern int yyparse();
extern AstNode* ast_root;

ErrorHandler g_error_handler_instance;
ErrorHandler* g_error_handler = &g_error_handler_instance;

namespace {

void runPipeline(const std::string& sourceLabel, FILE* inputStream) {
    g_error_handler_instance.clear();
    ast_root = nullptr;
    yyin = inputStream;

    std::cout << "\n>>> Processando: " << sourceLabel << "\n";

    int parseStatus = yyparse();

    if (ast_root != nullptr) {
        SemanticAnalyzer analyzer(g_error_handler_instance);
        analyzer.analyze(ast_root);
        analyzer.printReport(std::cout);
    } else if (parseStatus != 0) {
        g_error_handler_instance.printReport(std::cout);
    } else {
        std::cout << "Nenhuma AST foi gerada para '" << sourceLabel << "'.\n";
    }

    delete ast_root;
    ast_root = nullptr;
}

} // namespace

int main(int argc, char** argv) {
    if (argc > 1) {
        for (int i = 1; i < argc; ++i) {
            const std::string path = argv[i];
            FILE* file = std::fopen(path.c_str(), "r");
            if (!file) {
                std::cerr << "Erro ao abrir o arquivo '" << path << "'.\n";
                continue;
            }
            runPipeline(path, file);
            std::fclose(file);
        }
    } else {
        std::cout << "Modo interativo ativado. Insira o codigo TONTO (Ctrl+D para encerrar):\n";
        runPipeline("entrada_padrao", stdin);
    }

    return g_error_handler_instance.hasErrors() ? 1 : 0;
}