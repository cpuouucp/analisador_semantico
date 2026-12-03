#include "symbol_table.h"
#include <algorithm>
#include <unordered_set>

StereotypeKind SymbolTable::parseStereotype(const std::string& raw) {
    if (raw == "kind") return StereotypeKind::Kind;
    if (raw == "subkind") return StereotypeKind::Subkind;
    if (raw == "role") return StereotypeKind::Role;
    if (raw == "phase") return StereotypeKind::Phase;
    if (raw == "relator") return StereotypeKind::Relator;
    if (raw == "mode" || raw == "intrinsicMode" || raw == "intrisicMode" || raw == "extrinsicMode") {
        return StereotypeKind::Mode;
    }
    if (raw == "roleMixin") return StereotypeKind::RoleMixin;

    if (raw == "mediation") return StereotypeKind::Mediation;
    if (raw == "material") return StereotypeKind::Material;
    if (raw == "characterization") return StereotypeKind::Characterization;
    if (raw == "externalDependence") return StereotypeKind::ExternalDependence;

    if (raw == "event" || raw == "situation" || raw == "process" || raw == "category" ||
        raw == "mixin" || raw == "phaseMixin" || raw == "historicalRoleMixin" ||
        raw == "collective" || raw == "quantity" || raw == "quality" || raw == "historicalRole") {
        return StereotypeKind::OtherClass;
    }

    return StereotypeKind::OtherRelation;
}

std::string SymbolTable::stereotypeToString(StereotypeKind kind) {
    switch (kind) {
        case StereotypeKind::Kind: return "kind";
        case StereotypeKind::Subkind: return "subkind";
        case StereotypeKind::Role: return "role";
        case StereotypeKind::Phase: return "phase";
        case StereotypeKind::Relator: return "relator";
        case StereotypeKind::Mode: return "mode";
        case StereotypeKind::RoleMixin: return "roleMixin";
        case StereotypeKind::Mediation: return "mediation";
        case StereotypeKind::Material: return "material";
        case StereotypeKind::Characterization: return "characterization";
        case StereotypeKind::ExternalDependence: return "externalDependence";
        case StereotypeKind::OtherClass: return "class";
        case StereotypeKind::OtherRelation: return "relation";
        case StereotypeKind::None:
        default: return "none";
    }
}

void SymbolTable::registerPackage(const std::string& name, bool isImport, int line) {
    packages_.push_back(PackageSymbol{name, isImport, line});
    if (!isImport) {
        currentPackage_ = name;
    }
}

void SymbolTable::addOrUpdateClass(const ClassSymbol& sym) {
    ClassSymbol copy = sym;
    if (copy.packageName.empty()) {
        copy.packageName = currentPackage_;
    }
    if (copy.stereotype == StereotypeKind::None && !copy.rawStereotype.empty()) {
        copy.stereotype = parseStereotype(copy.rawStereotype);
    }

    auto it = classIndex_.find(copy.name);
    if (it == classIndex_.end()) {
        size_t idx = classes_.size();
        classes_.push_back(std::move(copy));
        classIndex_[classes_[idx].name] = idx;
    } else {
        ClassSymbol& existing = classes_[it->second];
        if (existing.stereotype == StereotypeKind::None && copy.stereotype != StereotypeKind::None) {
            existing.stereotype = copy.stereotype;
            existing.rawStereotype = copy.rawStereotype;
        }
        for (const auto& p : copy.parents) {
            if (std::find(existing.parents.begin(), existing.parents.end(), p) == existing.parents.end()) {
                existing.parents.push_back(p);
            }
        }
        for (const auto& a : copy.attributes) {
            existing.attributes.push_back(a);
        }
        for (const auto& r : copy.internalRelations) {
            existing.internalRelations.push_back(r);
        }
        if (existing.line == 0) {
            existing.line = copy.line;
        }
    }
}

void SymbolTable::addGenset(const GensetSymbol& gs) {
    GensetSymbol copy = gs;
    if (copy.packageName.empty()) {
        copy.packageName = currentPackage_;
    }
    gensets_.push_back(std::move(copy));
}

void SymbolTable::addRelation(const RelationInfo& rel) {
    RelationInfo copy = rel;
    if (copy.stereotype == StereotypeKind::None && !copy.rawStereotype.empty()) {
        copy.stereotype = parseStereotype(copy.rawStereotype);
    }
    relations_.push_back(std::move(copy));
}

void SymbolTable::addEnum(const std::string& name, int line) {
    (void)line;
    if (std::find(enums_.begin(), enums_.end(), name) == enums_.end()) {
        enums_.push_back(name);
    }
}

void SymbolTable::addDatatype(const std::string& name, int line) {
    (void)line;
    if (std::find(datatypes_.begin(), datatypes_.end(), name) == datatypes_.end()) {
        datatypes_.push_back(name);
    }
}

const ClassSymbol* SymbolTable::findClass(const std::string& name) const {
    auto it = classIndex_.find(name);
    if (it == classIndex_.end()) return nullptr;
    return &classes_[it->second];
}

ClassSymbol* SymbolTable::findMutableClass(const std::string& name) {
    auto it = classIndex_.find(name);
    if (it == classIndex_.end()) return nullptr;
    return &classes_[it->second];
}

std::vector<std::string> SymbolTable::findAncestors(const std::string& className) const {
    std::vector<std::string> ancestors;
    std::unordered_set<std::string> visited;
    std::vector<std::string> stack;

    const ClassSymbol* start = findClass(className);
    if (!start) return ancestors;

    for (const auto& p : start->parents) {
        stack.push_back(p);
    }

    while (!stack.empty()) {
        std::string curr = stack.back();
        stack.pop_back();

        if (!visited.insert(curr).second) {
            continue; // evita loop caso haja ciclo em modelos com erro
        }
        ancestors.push_back(curr);

        const ClassSymbol* parentSym = findClass(curr);
        if (parentSym) {
            for (const auto& gp : parentSym->parents) {
                stack.push_back(gp);
            }
        }
    }

    return ancestors;
}

std::vector<std::string> SymbolTable::findRootKinds(const std::string& className) const {
    std::vector<std::string> roots;
    std::unordered_set<std::string> seen;

    for (const auto& ancName : findAncestors(className)) {
        const ClassSymbol* anc = findClass(ancName);
        if (anc && anc->stereotype == StereotypeKind::Kind && seen.insert(anc->name).second) {
            roots.push_back(anc->name);
        }
    }
    return roots;
}

bool SymbolTable::hasAncestorWithStereotype(const std::string& className, StereotypeKind targetStereotype) const {
    for (const auto& ancName : findAncestors(className)) {
        const ClassSymbol* anc = findClass(ancName);
        if (anc && anc->stereotype == targetStereotype) {
            return true;
        }
    }
    return false;
}

std::vector<const ClassSymbol*> SymbolTable::findSiblingPhases(const ClassSymbol& phaseClass) const {
    std::vector<const ClassSymbol*> siblings;
    std::unordered_set<std::string> targetParents(phaseClass.parents.begin(), phaseClass.parents.end());

    for (const auto& cls : classes_) {
        if (cls.name == phaseClass.name || cls.stereotype != StereotypeKind::Phase) {
            continue;
        }
        bool sharesParent = false;
        for (const auto& p : cls.parents) {
            if (targetParents.count(p) > 0) {
                sharesParent = true;
                break;
            }
        }
        if (sharesParent) {
            siblings.push_back(&cls);
        }
    }
    return siblings;
}

std::vector<const RelationInfo*> SymbolTable::findRelationsFromOrTo(const std::string& className) const {
    std::vector<const RelationInfo*> result;
    for (const auto& rel : relations_) {
        if (rel.origin == className || rel.target == className) {
            result.push_back(&rel);
        }
    }
    return result;
}

std::vector<const GensetSymbol*> SymbolTable::findGensetsWithGeneral(const std::string& generalClass) const {
    std::vector<const GensetSymbol*> result;
    for (const auto& gs : gensets_) {
        if (gs.general == generalClass) {
            result.push_back(&gs);
        }
    }
    return result;
}

std::vector<const GensetSymbol*> SymbolTable::findGensetsContainingSpecific(const std::string& specificClass) const {
    std::vector<const GensetSymbol*> result;
    for (const auto& gs : gensets_) {
        if (std::find(gs.specifics.begin(), gs.specifics.end(), specificClass) != gs.specifics.end()) {
            result.push_back(&gs);
        }
    }
    return result;
}