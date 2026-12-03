#pragma once

#include <ostream>
#include <string>
#include <vector>

enum class DiagnosticSeverity {
    LexicalError,
    SyntaxError,
    SemanticError,
    SemanticWarning,
    Coercion
};

struct DiagnosticEntry {
    DiagnosticSeverity severity = DiagnosticSeverity::SemanticError;
    int line = 0;
    int column = 0;
    std::string message;
    std::string suggestion;
};

class ErrorHandler {
public:
    ErrorHandler() = default;
    ~ErrorHandler() = default;

    void clear();

    void reportLexicalError(int line, int column,
                            const std::string& message,
                            const std::string& suggestion = "");

    void reportSyntaxError(int line, int column,
                           const std::string& message,
                           const std::string& suggestion = "");

    void reportSemanticError(int line, int column,
                             const std::string& message,
                             const std::string& suggestion = "");

    void reportSemanticWarning(int line, int column,
                               const std::string& message,
                               const std::string& suggestion = "");

    void reportCoercion(int line, int column,
                        const std::string& message,
                        const std::string& suggestion = "");

    bool hasErrors() const;
    int errorCount() const;
    int warningCount() const;
    int coercionCount() const;

    const std::vector<DiagnosticEntry>& getEntries() const { return entries_; }
    void printReport(std::ostream& out) const;

private:
    static std::string severityLabel(DiagnosticSeverity sev);
    void addEntry(DiagnosticSeverity sev, int line, int column,
                  const std::string& message, const std::string& suggestion);

    std::vector<DiagnosticEntry> entries_;
};