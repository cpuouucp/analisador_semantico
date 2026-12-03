#pragma once

#include <memory>
#include <ostream>
#include <string>
#include <vector>
#include "ast.h"
#include "symbol_table.h"
#include "error_handler.h"

struct PatternMatch {
    std::string patternName;
    std::string targetName;
    bool isComplete = false;
    bool fromOverload = false;
    int line = 0;
    std::string summary;
    std::vector<std::string> missingOrNotes;
};

class IPatternRule {
public:
    virtual ~IPatternRule() = default;
    virtual void evaluate(SymbolTable& table,
                          ErrorHandler& errors,
                          std::vector<PatternMatch>& matches) const = 0;
};

class SemanticAstPopulator : public AstVisitor {
public:
    explicit SemanticAstPopulator(SymbolTable& table);

    void visit(ProgramNode& node) override;
    void visit(BlockNode& node) override;
    void visit(PackageNode& node) override;
    void visit(ParentListNode& node) override;
    void visit(SpecificListNode& node) override;
    void visit(AttributeNode& node) override;
    void visit(RelationNode& node) override;
    void visit(ClassNode& node) override;
    void visit(GensetNode& node) override;
    void visit(EnumNode& node) override;
    void visit(DatatypeNode& node) override;

private:
    SymbolTable& table_;
    std::string currentClassName_;
};

class SemanticAnalyzer {
public:
    SemanticAnalyzer();
    explicit SemanticAnalyzer(ErrorHandler& externalErrors);

    void analyze(AstNode* root);
    void printReport(std::ostream& out) const;

    const SymbolTable& getSymbolTable() const { return symbols_; }
    const ErrorHandler& getErrorHandler() const { return errors_; }
    const std::vector<PatternMatch>& getMatches() const { return matches_; }

private:
    void registerDefaultRules();

    SymbolTable ownedSymbols_;
    ErrorHandler ownedErrors_;

    SymbolTable& symbols_;
    ErrorHandler& errors_;

    std::vector<PatternMatch> matches_;
    std::vector<std::unique_ptr<IPatternRule>> rules_;
};