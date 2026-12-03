#pragma once

#include <string>
#include <unordered_map>
#include <vector>

enum class StereotypeKind {
    None,
    Kind,
    Subkind,
    Role,
    Phase,
    Relator,
    Mode,
    RoleMixin,
    OtherClass,
    Mediation,
    Material,
    Characterization,
    ExternalDependence,
    OtherRelation
};

struct AttributeInfo {
    std::string name;
    std::string type;
    int line = 0;
};

struct RelationInfo {
    std::string rawStereotype;
    StereotypeKind stereotype = StereotypeKind::None;
    std::string origin;
    std::string target;
    std::string relationName;
    bool isInternal = false;
    int line = 0;
    bool coerced = false;
};

struct ClassSymbol {
    std::string name;
    std::string rawStereotype;
    StereotypeKind stereotype = StereotypeKind::None;
    std::string packageName;
    std::vector<std::string> parents;
    std::vector<AttributeInfo> attributes;
    std::vector<RelationInfo> internalRelations;
    int line = 0;
    bool coerced = false;
};

struct GensetSymbol {
    std::string name;
    std::string general;
    std::vector<std::string> specifics;
    std::string packageName;
    bool isDisjoint = false;
    bool isComplete = false;
    int line = 0;
    bool coerced = false;
};

struct PackageSymbol {
    std::string name;
    bool isImport = false;
    int line = 0;
};

class SymbolTable {
public:
    static StereotypeKind parseStereotype(const std::string& raw);
    static std::string stereotypeToString(StereotypeKind kind);

    void registerPackage(const std::string& name, bool isImport, int line);
    const std::string& currentPackage() const { return currentPackage_; }

    void addOrUpdateClass(const ClassSymbol& sym);
    void addGenset(const GensetSymbol& gs);
    void addRelation(const RelationInfo& rel);
    void addEnum(const std::string& name, int line);
    void addDatatype(const std::string& name, int line);

    const ClassSymbol* findClass(const std::string& name) const;
    ClassSymbol* findMutableClass(const std::string& name);

    const std::vector<ClassSymbol>& getClasses() const { return classes_; }
    std::vector<ClassSymbol>& getMutableClasses() { return classes_; }
    const std::vector<GensetSymbol>& getGensets() const { return gensets_; }
    std::vector<GensetSymbol>& getMutableGensets() { return gensets_; }
    const std::vector<RelationInfo>& getRelations() const { return relations_; }
    std::vector<RelationInfo>& getMutableRelations() { return relations_; }
    const std::vector<PackageSymbol>& getPackages() const { return packages_; }
    const std::vector<std::string>& getEnums() const { return enums_; }
    const std::vector<std::string>& getDatatypes() const { return datatypes_; }

    // Consultas ontologicas uteis para os padroes (ODPs)
    std::vector<std::string> findAncestors(const std::string& className) const;
    std::vector<std::string> findRootKinds(const std::string& className) const;
    bool hasAncestorWithStereotype(const std::string& className, StereotypeKind targetStereotype) const;
    std::vector<const ClassSymbol*> findSiblingPhases(const ClassSymbol& phaseClass) const;
    std::vector<const RelationInfo*> findRelationsFromOrTo(const std::string& className) const;
    std::vector<const GensetSymbol*> findGensetsWithGeneral(const std::string& generalClass) const;
    std::vector<const GensetSymbol*> findGensetsContainingSpecific(const std::string& specificClass) const;

private:
    std::string currentPackage_ = "default_package";
    std::vector<PackageSymbol> packages_;
    std::vector<ClassSymbol> classes_;
    std::vector<GensetSymbol> gensets_;
    std::vector<RelationInfo> relations_;
    std::vector<std::string> enums_;
    std::vector<std::string> datatypes_;

    std::unordered_map<std::string, size_t> classIndex_;
};