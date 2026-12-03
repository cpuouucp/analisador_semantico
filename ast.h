#pragma once

#include <memory>
#include <string>
#include <vector>

class AstVisitor;

class AstNode {
public:
    explicit AstNode(int line = 0) : line_(line) {}
    virtual ~AstNode() = default;

    int getLine() const { return line_; }
    virtual void accept(AstVisitor& visitor) = 0;

protected:
    int line_ = 0;
};

class BlockNode : public AstNode {
public:
    explicit BlockNode(int line = 0) : AstNode(line) {}
    ~BlockNode() override;

    void addChild(AstNode* child);
    const std::vector<AstNode*>& getChildren() const { return children_; }
    std::vector<AstNode*> releaseChildren();

    void accept(AstVisitor& visitor) override;

private:
    std::vector<AstNode*> children_;
};

class ProgramNode : public AstNode {
public:
    explicit ProgramNode(int line = 0) : AstNode(line) {}
    ~ProgramNode() override;

    void addChild(AstNode* child);
    const std::vector<AstNode*>& getChildren() const { return children_; }

    void accept(AstVisitor& visitor) override;

private:
    std::vector<AstNode*> children_;
};

class PackageNode : public AstNode {
public:
    PackageNode(std::string name, bool isImport, int line = 0);

    const std::string& getName() const { return name_; }
    bool isImport() const { return isImport_; }

    void accept(AstVisitor& visitor) override;

private:
    std::string name_;
    bool isImport_ = false;
};

class ParentListNode : public AstNode {
public:
    explicit ParentListNode(int line = 0) : AstNode(line) {}

    void addParent(const std::string& parent);
    void addParentFromNode(AstNode* node);
    const std::vector<std::string>& getParents() const { return parents_; }

    void accept(AstVisitor& visitor) override;

private:
    std::vector<std::string> parents_;
};

class SpecificListNode : public AstNode {
public:
    explicit SpecificListNode(int line = 0) : AstNode(line) {}

    void addSpecific(const std::string& specific);
    void addSpecificFromNode(AstNode* node);
    const std::vector<std::string>& getSpecifics() const { return specifics_; }

    void accept(AstVisitor& visitor) override;

private:
    std::vector<std::string> specifics_;
};

class AttributeNode : public AstNode {
public:
    AttributeNode(std::string name, std::string type, int line = 0);

    const std::string& getName() const { return name_; }
    const std::string& getType() const { return type_; }

    void accept(AstVisitor& visitor) override;

private:
    std::string name_;
    std::string type_;
};

class RelationNode : public AstNode {
public:
    RelationNode(std::string stereotype,
                 std::string origin,
                 std::string target,
                 std::string relationName = "",
                 bool isInternal = false,
                 int line = 0);

    void setStereotype(const std::string& s) { stereotype_ = s; }
    void setOrigin(const std::string& o) { origin_ = o; }
    void setTarget(const std::string& t) { target_ = t; }
    void setRelationName(const std::string& r) { relationName_ = r; }
    void setInternal(bool internal) { isInternal_ = internal; }

    const std::string& getStereotype() const { return stereotype_; }
    const std::string& getOrigin() const { return origin_; }
    const std::string& getTarget() const { return target_; }
    const std::string& getRelationName() const { return relationName_; }
    bool isInternal() const { return isInternal_; }

    void accept(AstVisitor& visitor) override;

private:
    std::string stereotype_;
    std::string origin_;
    std::string target_;
    std::string relationName_;
    bool isInternal_ = false;
};

class ClassNode : public AstNode {
public:
    ClassNode(std::string stereotype, std::string name, int line = 0);
    ~ClassNode() override;

    void addParentsFrom(AstNode* parentsNode);
    void addBody(AstNode* bodyNode);

    const std::string& getStereotype() const { return stereotype_; }
    const std::string& getName() const { return name_; }
    const std::vector<std::string>& getParents() const { return parents_; }
    const std::vector<AttributeNode*>& getAttributes() const { return attributes_; }
    const std::vector<RelationNode*>& getInternalRelations() const { return internalRelations_; }

    void accept(AstVisitor& visitor) override;

private:
    std::string stereotype_;
    std::string name_;
    std::vector<std::string> parents_;
    std::vector<AttributeNode*> attributes_;
    std::vector<RelationNode*> internalRelations_;
};

class GensetNode : public AstNode {
public:
    GensetNode(std::string name,
               std::string general,
               bool isDisjoint,
               bool isComplete,
               int line = 0);

    void addSpecificsFrom(AstNode* specificsNode);

    const std::string& getName() const { return name_; }
    const std::string& getGeneral() const { return general_; }
    bool isDisjoint() const { return isDisjoint_; }
    bool isComplete() const { return isComplete_; }
    const std::vector<std::string>& getSpecifics() const { return specifics_; }

    void accept(AstVisitor& visitor) override;

private:
    std::string name_;
    std::string general_;
    bool isDisjoint_ = false;
    bool isComplete_ = false;
    std::vector<std::string> specifics_;
};

class EnumNode : public AstNode {
public:
    explicit EnumNode(std::string name, int line = 0);

    const std::string& getName() const { return name_; }
    void accept(AstVisitor& visitor) override;

private:
    std::string name_;
};

class DatatypeNode : public AstNode {
public:
    explicit DatatypeNode(std::string name, int line = 0);

    const std::string& getName() const { return name_; }
    void accept(AstVisitor& visitor) override;

private:
    std::string name_;
};

class AstVisitor {
public:
    virtual ~AstVisitor() = default;

    virtual void visit(ProgramNode& node) = 0;
    virtual void visit(BlockNode& node) = 0;
    virtual void visit(PackageNode& node) = 0;
    virtual void visit(ParentListNode& node) = 0;
    virtual void visit(SpecificListNode& node) = 0;
    virtual void visit(AttributeNode& node) = 0;
    virtual void visit(RelationNode& node) = 0;
    virtual void visit(ClassNode& node) = 0;
    virtual void visit(GensetNode& node) = 0;
    virtual void visit(EnumNode& node) = 0;
    virtual void visit(DatatypeNode& node) = 0;
};