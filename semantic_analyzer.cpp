#include "semantic_analyzer.h"
#include <algorithm>
#include <unordered_set>

namespace {

std::string joinStrings(const std::vector<std::string>& items, const std::string& sep = ", ") {
    std::string out;
    for (size_t i = 0; i < items.size(); ++i) {
        if (i > 0) out += sep;
        out += items[i];
    }
    return out;
}

bool containsString(const std::vector<std::string>& vec, const std::string& target) {
    return std::find(vec.begin(), vec.end(), target) != vec.end();
}

std::vector<RelationInfo> collectRelationsForClass(const SymbolTable& table, const std::string& className) {
    std::vector<RelationInfo> rels;
    for (const auto& r : table.getRelations()) {
        if (r.origin == className || r.target == className) {
            rels.push_back(r);
        }
    }
    if (const ClassSymbol* cls = table.findClass(className)) {
        for (const auto& ir : cls->internalRelations) {
            RelationInfo copy = ir;
            if (copy.origin.empty()) copy.origin = className;
            rels.push_back(copy);
        }
    }
    return rels;
}

// 1. Subkind Pattern:
// kind GeneralClass + >= 2 subkinds specializing GeneralClass + genset with general=GeneralClass and specifics>=2
// (PDF: "complete" is optional, "disjoint" applies to subkinds)
class SubkindPatternRule : public IPatternRule {
public:
    void evaluate(SymbolTable& table,
                  ErrorHandler& errors,
                  std::vector<PatternMatch>& matches) const override {
        for (const auto& cls : table.getClasses()) {
            if (cls.stereotype != StereotypeKind::Kind) continue;

            std::vector<const ClassSymbol*> subkinds;
            for (const auto& cand : table.getClasses()) {
                if (cand.stereotype == StereotypeKind::Subkind &&
                    (containsString(cand.parents, cls.name) ||
                     table.hasAncestorWithStereotype(cand.name, StereotypeKind::Kind))) {
                    // Verifica se o ancestral kind alcancavel inclui cls.name
                    auto roots = table.findRootKinds(cand.name);
                    if (containsString(cand.parents, cls.name) || containsString(roots, cls.name)) {
                        subkinds.push_back(&cand);
                    }
                }
            }

            if (subkinds.empty()) continue;

            auto gensets = table.findGensetsWithGeneral(cls.name);
            const GensetSymbol* matchedGs = nullptr;
            for (const auto* gs : gensets) {
                bool coversSubkind = false;
                for (const auto* sk : subkinds) {
                    if (containsString(gs->specifics, sk->name)) {
                        coversSubkind = true;
                        break;
                    }
                }
                if (coversSubkind) {
                    matchedGs = gs;
                    break;
                }
            }

            std::vector<std::string> missing;
            if (subkinds.size() < 2) {
                missing.push_back("ao menos 2 subkinds especializando '" + cls.name + "'");
            }
            if (!matchedGs) {
                missing.push_back("genset declarando 'general " + cls.name + "' e 'specifics'");
            } else if (matchedGs->specifics.size() < 2) {
                missing.push_back("genset '" + matchedGs->name + "' com ao menos 2 specifics");
            }

            PatternMatch m;
            m.patternName = "Subkind Pattern";
            m.targetName = cls.name;
            m.line = cls.line;
            m.missingOrNotes = missing;

            if (missing.empty()) {
                m.isComplete = true;
                m.fromOverload = false;
                m.summary = "Padrao Subkind completo em '" + cls.name + "' (genset '" + matchedGs->name + "')";
            } else {
                m.isComplete = false;
                m.fromOverload = true;
                m.summary = "Padrao Subkind incompleto (sobrecarga) em '" + cls.name + "'";
                errors.reportSemanticWarning(
                    cls.line, 1,
                    m.summary + ": faltando " + joinStrings(missing, "; "),
                    "Adicione subkinds adicionais e/ou o genset com 'general " + cls.name + "'."
                );
                if (!matchedGs) {
                    GensetSymbol coercedGs;
                    coercedGs.name = "CoercedGenset_" + cls.name;
                    coercedGs.general = cls.name;
                    for (const auto* sk : subkinds) coercedGs.specifics.push_back(sk->name);
                    coercedGs.isDisjoint = true;
                    coercedGs.line = cls.line;
                    coercedGs.coerced = true;
                    table.addGenset(coercedGs);
                    errors.reportCoercion(
                        cls.line, 1,
                        "Coercao aplicada: inferido genset '" + coercedGs.name + "' para '" + cls.name + "'."
                    );
                }
            }
            matches.push_back(m);
        }
    }
};

// 2. Role Pattern:
// kind GeneralClass + >= 2 roles specializing GeneralClass + genset ("complete" optional, "disjoint" doesn't apply to roles)
class RolePatternRule : public IPatternRule {
public:
    void evaluate(SymbolTable& table,
                  ErrorHandler& errors,
                  std::vector<PatternMatch>& matches) const override {
        for (const auto& cls : table.getClasses()) {
            if (cls.stereotype != StereotypeKind::Kind) continue;

            std::vector<const ClassSymbol*> roles;
            for (const auto& cand : table.getClasses()) {
                if (cand.stereotype == StereotypeKind::Role) {
                    auto roots = table.findRootKinds(cand.name);
                    if (containsString(cand.parents, cls.name) || containsString(roots, cls.name)) {
                        roles.push_back(&cand);
                    }
                }
            }

            if (roles.empty()) continue;

            auto gensets = table.findGensetsWithGeneral(cls.name);
            const GensetSymbol* matchedGs = nullptr;
            for (const auto* gs : gensets) {
                for (const auto* r : roles) {
                    if (containsString(gs->specifics, r->name)) {
                        matchedGs = gs;
                        break;
                    }
                }
                if (matchedGs) break;
            }

            std::vector<std::string> missing;
            if (roles.size() < 2) {
                missing.push_back("ao menos 2 roles especializando '" + cls.name + "'");
            }
            if (!matchedGs) {
                missing.push_back("genset para 'general " + cls.name + "'");
            } else if (matchedGs->isDisjoint) {
                missing.push_back("'disjoint' nao se aplica a roles no genset '" + matchedGs->name + "'");
            }

            PatternMatch m;
            m.patternName = "Role Pattern";
            m.targetName = cls.name;
            m.line = cls.line;
            m.missingOrNotes = missing;

            if (missing.empty()) {
                m.isComplete = true;
                m.fromOverload = false;
                m.summary = "Padrao Role completo em '" + cls.name + "'";
            } else {
                m.isComplete = false;
                m.fromOverload = true;
                m.summary = "Padrao Role incompleto (sobrecarga) em '" + cls.name + "'";
                errors.reportSemanticWarning(
                    cls.line, 1,
                    m.summary + ": " + joinStrings(missing, "; "),
                    "Verifique os roles associados a '" + cls.name + "' e remova 'disjoint' se presente em genset de roles."
                );
                if (matchedGs && matchedGs->isDisjoint) {
                    for (auto& mutGs : table.getMutableGensets()) {
                        if (mutGs.name == matchedGs->name) {
                            mutGs.isDisjoint = false;
                            mutGs.coerced = true;
                            errors.reportCoercion(
                                mutGs.line, 1,
                                "Coercao aplicada: removido 'disjoint' do genset de roles '" + mutGs.name + "'."
                            );
                        }
                    }
                }
            }
            matches.push_back(m);
        }
    }
};

// 3. Phase Pattern:
// kind GeneralClass + >= 2 phases specializing GeneralClass + disjoint genset ("disjoint" mandatory, "complete" optional)
class PhasePatternRule : public IPatternRule {
public:
    void evaluate(SymbolTable& table,
                  ErrorHandler& errors,
                  std::vector<PatternMatch>& matches) const override {
        for (const auto& cls : table.getClasses()) {
            if (cls.stereotype != StereotypeKind::Kind) continue;

            std::vector<const ClassSymbol*> phases;
            for (const auto& cand : table.getClasses()) {
                if (cand.stereotype == StereotypeKind::Phase) {
                    auto roots = table.findRootKinds(cand.name);
                    if (containsString(cand.parents, cls.name) || containsString(roots, cls.name)) {
                        phases.push_back(&cand);
                    }
                }
            }

            if (phases.empty()) continue;

            auto gensets = table.findGensetsWithGeneral(cls.name);
            const GensetSymbol* matchedGs = nullptr;
            for (const auto* gs : gensets) {
                for (const auto* p : phases) {
                    if (containsString(gs->specifics, p->name)) {
                        matchedGs = gs;
                        break;
                    }
                }
                if (matchedGs) break;
            }

            std::vector<std::string> missing;
            if (phases.size() < 2) {
                missing.push_back("ao menos 2 phases (fases irmas) para '" + cls.name + "'");
            }
            if (!matchedGs) {
                missing.push_back("genset para 'general " + cls.name + "'");
            } else if (!matchedGs->isDisjoint) {
                missing.push_back("qualificador 'disjoint' obrigatorio no genset '" + matchedGs->name + "'");
            }

            PatternMatch m;
            m.patternName = "Phase Pattern";
            m.targetName = cls.name;
            m.line = cls.line;
            m.missingOrNotes = missing;

            if (missing.empty()) {
                m.isComplete = true;
                m.fromOverload = false;
                m.summary = "Padrao Phase completo em '" + cls.name + "'";
            } else {
                m.isComplete = false;
                m.fromOverload = true;
                m.summary = "Padrao Phase incompleto (sobrecarga) em '" + cls.name + "'";
                errors.reportSemanticWarning(
                    cls.line, 1,
                    m.summary + ": " + joinStrings(missing, "; "),
                    "Declare ao menos duas phases irmas e um genset 'disjoint' com 'general " + cls.name + "'."
                );
                if (matchedGs && !matchedGs->isDisjoint) {
                    for (auto& mutGs : table.getMutableGensets()) {
                        if (mutGs.name == matchedGs->name) {
                            mutGs.isDisjoint = true;
                            mutGs.coerced = true;
                            errors.reportCoercion(
                                mutGs.line, 1,
                                "Coercao aplicada: forcado 'disjoint' no genset de phases '" + mutGs.name + "'."
                            );
                        }
                    }
                }
            }
            matches.push_back(m);
        }
    }
};

// 4. Relator Pattern:
// relator with >= 2 @mediation relations and >= 1 @material relation
class RelatorPatternRule : public IPatternRule {
public:
    void evaluate(SymbolTable& table,
                  ErrorHandler& errors,
                  std::vector<PatternMatch>& matches) const override {
        for (const auto& cls : table.getClasses()) {
            if (cls.stereotype != StereotypeKind::Relator) continue;

            auto rels = collectRelationsForClass(table, cls.name);
            int mediationCount = 0;
            for (const auto& r : rels) {
                if (r.stereotype == StereotypeKind::Mediation) {
                    mediationCount++;
                }
            }

            int materialCount = 0;
            for (const auto& r : table.getRelations()) {
                if (r.stereotype == StereotypeKind::Material) {
                    materialCount++;
                }
            }

            std::vector<std::string> missing;
            if (mediationCount < 2) {
                missing.push_back("pelo menos 2 relacoes @mediation (encontradas: " + std::to_string(mediationCount) + ")");
            }
            if (materialCount < 1) {
                missing.push_back("pelo menos 1 relacao @material");
            }

            PatternMatch m;
            m.patternName = "Relator Pattern";
            m.targetName = cls.name;
            m.line = cls.line;
            m.missingOrNotes = missing;

            if (missing.empty()) {
                m.isComplete = true;
                m.fromOverload = false;
                m.summary = "Padrao Relator completo em '" + cls.name + "'";
            } else {
                m.isComplete = false;
                m.fromOverload = true;
                m.summary = "Padrao Relator incompleto (sobrecarga) em '" + cls.name + "'";
                errors.reportSemanticWarning(
                    cls.line, 1,
                    m.summary + ": faltando " + joinStrings(missing, "; "),
                    "Conecte o relator '" + cls.name + "' a >= 2 @mediation e inclua uma relacao @material."
                );
                if (materialCount < 1) {
                    RelationInfo coercedMat;
                    coercedMat.rawStereotype = "material";
                    coercedMat.stereotype = StereotypeKind::Material;
                    coercedMat.origin = cls.name;
                    coercedMat.target = cls.name;
                    coercedMat.relationName = "coercedMaterialRelation";
                    coercedMat.line = cls.line;
                    coercedMat.coerced = true;
                    table.addRelation(coercedMat);
                    errors.reportCoercion(
                        cls.line, 1,
                        "Coercao aplicada: registrada relacao @material sintetica para '" + cls.name + "'."
                    );
                }
            }
            matches.push_back(m);
        }
    }
};

// 5. Mode Pattern:
// mode with @characterization and @externalDependence
class ModePatternRule : public IPatternRule {
public:
    void evaluate(SymbolTable& table,
                  ErrorHandler& errors,
                  std::vector<PatternMatch>& matches) const override {
        for (const auto& cls : table.getClasses()) {
            if (cls.stereotype != StereotypeKind::Mode) continue;

            auto rels = collectRelationsForClass(table, cls.name);
            bool hasCharacterization = false;
            bool hasExternalDependence = false;

            for (const auto& r : rels) {
                if (r.stereotype == StereotypeKind::Characterization) {
                    hasCharacterization = true;
                } else if (r.stereotype == StereotypeKind::ExternalDependence) {
                    hasExternalDependence = true;
                }
            }

            std::vector<std::string> missing;
            if (!hasCharacterization) {
                missing.push_back("relacao @characterization");
            }
            if (!hasExternalDependence) {
                missing.push_back("relacao @externalDependence");
            }

            PatternMatch m;
            m.patternName = "Mode Pattern";
            m.targetName = cls.name;
            m.line = cls.line;
            m.missingOrNotes = missing;

            if (missing.empty()) {
                m.isComplete = true;
                m.fromOverload = false;
                m.summary = "Padrao Mode completo em '" + cls.name + "'";
            } else {
                m.isComplete = false;
                m.fromOverload = true;
                m.summary = "Padrao Mode incompleto (sobrecarga) em '" + cls.name + "'";
                errors.reportSemanticWarning(
                    cls.line, 1,
                    m.summary + ": faltando " + joinStrings(missing, " e "),
                    "Inclua @characterization e @externalDependence no bloco de '" + cls.name + "'."
                );
                if (!hasCharacterization) {
                    RelationInfo c;
                    c.rawStereotype = "characterization";
                    c.stereotype = StereotypeKind::Characterization;
                    c.origin = cls.name;
                    c.target = cls.parents.empty() ? cls.name : cls.parents.front();
                    c.isInternal = true;
                    c.line = cls.line;
                    c.coerced = true;
                    table.addRelation(c);
                    errors.reportCoercion(cls.line, 1, "Coercao aplicada: @characterization inferida para mode '" + cls.name + "'.");
                }
                if (!hasExternalDependence) {
                    RelationInfo e;
                    e.rawStereotype = "externalDependence";
                    e.stereotype = StereotypeKind::ExternalDependence;
                    e.origin = cls.name;
                    e.target = cls.name;
                    e.isInternal = true;
                    e.line = cls.line;
                    e.coerced = true;
                    table.addRelation(e);
                    errors.reportCoercion(cls.line, 1, "Coercao aplicada: @externalDependence inferida para mode '" + cls.name + "'.");
                }
            }
            matches.push_back(m);
        }
    }
};

// 6. RoleMixin Pattern:
// roleMixin with roles specializing it whose root kinds are distinct + disjoint genset
class RoleMixinPatternRule : public IPatternRule {
public:
    void evaluate(SymbolTable& table,
                  ErrorHandler& errors,
                  std::vector<PatternMatch>& matches) const override {
        for (const auto& cls : table.getClasses()) {
            if (cls.stereotype != StereotypeKind::RoleMixin) continue;

            std::vector<const ClassSymbol*> specializedRoles;
            std::unordered_set<std::string> distinctKinds;

            for (const auto& cand : table.getClasses()) {
                if (cand.stereotype == StereotypeKind::Role && containsString(cand.parents, cls.name)) {
                    specializedRoles.push_back(&cand);
                    for (const auto& rk : table.findRootKinds(cand.name)) {
                        distinctKinds.insert(rk);
                    }
                }
            }

            if (specializedRoles.empty()) continue;

            auto gensets = table.findGensetsWithGeneral(cls.name);
            bool hasGenset = !gensets.empty();

            std::vector<std::string> missing;
            if (specializedRoles.size() < 2) {
                missing.push_back("ao menos 2 roles especializando '" + cls.name + "'");
            }
            if (distinctKinds.size() < 2) {
                missing.push_back("roles herdando de 'kind's distintos");
            }
            if (!hasGenset) {
                missing.push_back("genset com 'general " + cls.name + "'");
            }

            PatternMatch m;
            m.patternName = "RoleMixin Pattern";
            m.targetName = cls.name;
            m.line = cls.line;
            m.missingOrNotes = missing;

            if (missing.empty()) {
                m.isComplete = true;
                m.fromOverload = false;
                m.summary = "Padrao RoleMixin completo em '" + cls.name + "'";
            } else {
                m.isComplete = false;
                m.fromOverload = true;
                m.summary = "Padrao RoleMixin incompleto (sobrecarga) em '" + cls.name + "'";
                errors.reportSemanticWarning(
                    cls.line, 1,
                    m.summary + ": " + joinStrings(missing, "; "),
                    "Garanta roles de kinds distintos especializando '" + cls.name + "' e um genset com 'general " + cls.name + "'."
                );
                if (!hasGenset) {
                    GensetSymbol gs;
                    gs.name = "CoercedRoleMixinGenset_" + cls.name;
                    gs.general = cls.name;
                    for (const auto* r : specializedRoles) gs.specifics.push_back(r->name);
                    gs.isDisjoint = true;
                    gs.line = cls.line;
                    gs.coerced = true;
                    table.addGenset(gs);
                    errors.reportCoercion(cls.line, 1, "Coercao aplicada: criado genset '" + gs.name + "' para '" + cls.name + "'.");
                }
            }
            matches.push_back(m);
        }
    }
};

} // namespace

// SemanticAstPopulator
SemanticAstPopulator::SemanticAstPopulator(SymbolTable& table) : table_(table) {}

void SemanticAstPopulator::visit(ProgramNode& node) {
    for (AstNode* child : node.getChildren()) {
        if (child) child->accept(*this);
    }
}

void SemanticAstPopulator::visit(BlockNode& node) {
    for (AstNode* child : node.getChildren()) {
        if (child) child->accept(*this);
    }
}

void SemanticAstPopulator::visit(PackageNode& node) {
    table_.registerPackage(node.getName(), node.isImport(), node.getLine());
}

void SemanticAstPopulator::visit(ParentListNode& node) {
    (void)node;
}

void SemanticAstPopulator::visit(SpecificListNode& node) {
    (void)node;
}

void SemanticAstPopulator::visit(AttributeNode& node) {
    if (!currentClassName_.empty()) {
        if (ClassSymbol* cls = table_.findMutableClass(currentClassName_)) {
            cls->attributes.push_back(AttributeInfo{node.getName(), node.getType(), node.getLine()});
        }
    }
}

void SemanticAstPopulator::visit(RelationNode& node) {
    RelationInfo rel;
    rel.rawStereotype = node.getStereotype();
    rel.stereotype = SymbolTable::parseStereotype(node.getStereotype());
    rel.origin = node.getOrigin().empty() ? currentClassName_ : node.getOrigin();
    rel.target = node.getTarget();
    rel.relationName = node.getRelationName();
    rel.isInternal = node.isInternal();
    rel.line = node.getLine();

    if (rel.isInternal && !currentClassName_.empty()) {
        if (ClassSymbol* cls = table_.findMutableClass(currentClassName_)) {
            cls->internalRelations.push_back(rel);
        }
    }
    table_.addRelation(rel);
}

void SemanticAstPopulator::visit(ClassNode& node) {
    ClassSymbol sym;
    sym.name = node.getName();
    sym.rawStereotype = node.getStereotype();
    sym.stereotype = SymbolTable::parseStereotype(node.getStereotype());
    sym.parents = node.getParents();
    sym.line = node.getLine();

    table_.addOrUpdateClass(sym);

    std::string prevClass = currentClassName_;
    currentClassName_ = sym.name;

    for (AttributeNode* attr : node.getAttributes()) {
        if (attr) attr->accept(*this);
    }
    for (RelationNode* rel : node.getInternalRelations()) {
        if (rel) {
            rel->setOrigin(sym.name);
            rel->setInternal(true);
            rel->accept(*this);
        }
    }

    currentClassName_ = prevClass;
}

void SemanticAstPopulator::visit(GensetNode& node) {
    GensetSymbol gs;
    gs.name = node.getName();
    gs.general = node.getGeneral();
    gs.specifics = node.getSpecifics();
    gs.isDisjoint = node.isDisjoint();
    gs.isComplete = node.isComplete();
    gs.line = node.getLine();
    table_.addGenset(gs);
}

void SemanticAstPopulator::visit(EnumNode& node) {
    table_.addEnum(node.getName(), node.getLine());
}

void SemanticAstPopulator::visit(DatatypeNode& node) {
    table_.addDatatype(node.getName(), node.getLine());
}

// SemanticAnalyzer
SemanticAnalyzer::SemanticAnalyzer()
    : symbols_(ownedSymbols_), errors_(ownedErrors_) {
    registerDefaultRules();
}

SemanticAnalyzer::SemanticAnalyzer(ErrorHandler& externalErrors)
    : symbols_(ownedSymbols_), errors_(externalErrors) {
    registerDefaultRules();
}

void SemanticAnalyzer::registerDefaultRules() {
    rules_.clear();
    rules_.push_back(std::make_unique<SubkindPatternRule>());
    rules_.push_back(std::make_unique<RolePatternRule>());
    rules_.push_back(std::make_unique<PhasePatternRule>());
    rules_.push_back(std::make_unique<RelatorPatternRule>());
    rules_.push_back(std::make_unique<ModePatternRule>());
    rules_.push_back(std::make_unique<RoleMixinPatternRule>());
}

void SemanticAnalyzer::analyze(AstNode* root) {
    matches_.clear();
    if (!root) {
        errors_.reportSemanticError(0, 1, "AST vazia: nada para analisar semanticamente.");
        return;
    }

    SemanticAstPopulator populator(symbols_);
    root->accept(populator);

    for (const auto& rule : rules_) {
        rule->evaluate(symbols_, errors_, matches_);
    }
}

void SemanticAnalyzer::printReport(std::ostream& out) const {
    out << "\n======================================================================\n";
    out << "                 RELATORIO DE ANALISE SEMANTICA (TONTO)               \n";
    out << "======================================================================\n";

    std::vector<const PatternMatch*> completeList;
    std::vector<const PatternMatch*> overloadList;

    for (const auto& m : matches_) {
        if (m.isComplete) {
            completeList.push_back(&m);
        } else if (m.fromOverload) {
            overloadList.push_back(&m);
        }
    }

    out << "\n[1] PADROES COMPLETOS IDENTIFICADOS (" << completeList.size() << "):\n";
    if (completeList.empty()) {
        out << "  - Nenhum padrao completo identificado.\n";
    } else {
        for (const auto* m : completeList) {
            out << "  - " << m->summary << " (linha " << m->line << ")\n";
        }
    }

    out << "\n[2] PADROES INCOMPLETOS IDENTIFICADOS POR SOBRECARGA (" << overloadList.size() << "):\n";
    if (overloadList.empty()) {
        out << "  - Nenhum padrao incompleto identificado por sobrecarga.\n";
    } else {
        for (const auto* m : overloadList) {
            out << "  - " << m->summary << " (linha " << m->line << ")\n";
            if (!m->missingOrNotes.empty()) {
                out << "    Detalhes: " << joinStrings(m->missingOrNotes, "; ") << "\n";
            }
        }
    }

    out << "\n[3] DIAGNOSTICOS, COERCOES E ERROS:\n";
    errors_.printReport(out);
    out << "======================================================================\n";
}