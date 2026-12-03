#include "error_handler.h"
#include <utility>

void ErrorHandler::clear() {
    entries_.clear();
}

void ErrorHandler::addEntry(DiagnosticSeverity sev,
                            int line,
                            int column,
                            const std::string& message,
                            const std::string& suggestion) {
    entries_.push_back(DiagnosticEntry{
        sev,
        line,
        column,
        message,
        suggestion
    });
}

void ErrorHandler::reportLexicalError(int line, int column,
                                      const std::string& message,
                                      const std::string& suggestion) {
    addEntry(DiagnosticSeverity::LexicalError, line, column, message, suggestion);
}

void ErrorHandler::reportSyntaxError(int line, int column,
                                     const std::string& message,
                                     const std::string& suggestion) {
    addEntry(DiagnosticSeverity::SyntaxError, line, column, message, suggestion);
}

void ErrorHandler::reportSemanticError(int line, int column,
                                       const std::string& message,
                                       const std::string& suggestion) {
    addEntry(DiagnosticSeverity::SemanticError, line, column, message, suggestion);
}

void ErrorHandler::reportSemanticWarning(int line, int column,
                                         const std::string& message,
                                         const std::string& suggestion) {
    addEntry(DiagnosticSeverity::SemanticWarning, line, column, message, suggestion);
}

void ErrorHandler::reportCoercion(int line, int column,
                                  const std::string& message,
                                  const std::string& suggestion) {
    addEntry(DiagnosticSeverity::Coercion, line, column, message, suggestion);
}

bool ErrorHandler::hasErrors() const {
    return errorCount() > 0;
}

int ErrorHandler::errorCount() const {
    int count = 0;
    for (const auto& e : entries_) {
        if (e.severity == DiagnosticSeverity::LexicalError ||
            e.severity == DiagnosticSeverity::SyntaxError ||
            e.severity == DiagnosticSeverity::SemanticError) {
            count++;
        }
    }
    return count;
}

int ErrorHandler::warningCount() const {
    int count = 0;
    for (const auto& e : entries_) {
        if (e.severity == DiagnosticSeverity::SemanticWarning) {
            count++;
        }
    }
    return count;
}

int ErrorHandler::coercionCount() const {
    int count = 0;
    for (const auto& e : entries_) {
        if (e.severity == DiagnosticSeverity::Coercion) {
            count++;
        }
    }
    return count;
}

std::string ErrorHandler::severityLabel(DiagnosticSeverity sev) {
    switch (sev) {
        case DiagnosticSeverity::LexicalError:    return "[ERRO LEXICO]";
        case DiagnosticSeverity::SyntaxError:     return "[ERRO SINTATICO]";
        case DiagnosticSeverity::SemanticError:   return "[ERRO SEMANTICO]";
        case DiagnosticSeverity::SemanticWarning: return "[SOBRECARGA / AVISO]";
        case DiagnosticSeverity::Coercion:        return "[COERCAO]";
        default:                                  return "[INFO]";
    }
}

void ErrorHandler::printReport(std::ostream& out) const {
    if (entries_.empty()) {
        out << "  - Nenhum erro, sobrecarga ou coercao registrada.\n";
        return;
    }

    for (const auto& e : entries_) {
        out << "  " << severityLabel(e.severity)
            << " (linha " << e.line << ", col " << e.column << "): "
            << e.message << "\n";
        if (!e.suggestion.empty()) {
            out << "      -> Sugestao: " << e.suggestion << "\n";
        }
    }

    out << "\n  Resumo de diagnosticos: "
        << errorCount() << " erro(s), "
        << warningCount() << " sobrecarga(s)/aviso(s), "
        << coercionCount() << " coercao(oes).\n";
}