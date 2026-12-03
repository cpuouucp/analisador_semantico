#include "ast.h"
#include <utility>

namespace {
template <typename T>
void deletePointers(std::vector<T*>& vec) {
    for (T* ptr : vec) {
        delete ptr;
    }
    vec.clear();
}
} // namespace

// BlockNode
BlockNode::~BlockNode() {
    deletePointers(children_);
}

void BlockNode::addChild(AstNode* child) {
    if (child) {
        children_.push_back(child);
    }
}

std::vector<AstNode*> BlockNode::releaseChildren() {
    std::vector<AstNode*> out = std::move(children_);
    children_.clear();
    return out;
}

void BlockNode::accept(AstVisitor& visitor) {
    visitor.visit(*this);
}

// ProgramNode
ProgramNode::~ProgramNode() {
    deletePointers(children_);
}

void ProgramNode::addChild(AstNode* child) {
    if (child) {
        children_.push_back(child);
    }
}

void ProgramNode::accept(AstVisitor& visitor) {
    visitor.visit(*this);
}

// PackageNode
PackageNode::PackageNode(std::string name, bool isImport, int line)
    : AstNode(line), name_(std::move(name)), isImport_(isImport) {}

void PackageNode::accept(AstVisitor& visitor) {
    visitor.visit(*this);
}

// ParentListNode
void ParentListNode::addParent(const std::string& parent) {
    if (!parent.empty()) {
        parents_.push_back(parent);
    }
}

void ParentListNode::addParentFromNode(AstNode* node) {
    if (auto* pl = dynamic_cast<ParentListNode*>(node)) {
        for (const auto& p : pl->getParents()) {
            parents_.push_back(p);
        }
        delete pl;
    }
}

void ParentListNode::accept(AstVisitor& visitor) {
    visitor.visit(*this);
}

// SpecificListNode
void SpecificListNode::addSpecific(const std::string& specific) {
    if (!specific.empty()) {
        specifics_.push_back(specific);
    }
}

void SpecificListNode::addSpecificFromNode(AstNode* node) {
    if (auto* sl = dynamic_cast<SpecificListNode*>(node)) {
        for (const auto& s : sl->getSpecifics()) {
            specifics_.push_back(s);
        }
        delete sl;
    }
}

void SpecificListNode::accept(AstVisitor& visitor) {
    visitor.visit(*this);
}

// AttributeNode
AttributeNode::AttributeNode(std::string name, std::string type, int line)
    : AstNode(line), name_(std::move(name)), type_(std::move(type)) {}

void AttributeNode::accept(AstVisitor& visitor) {
    visitor.visit(*this);
}

// RelationNode
RelationNode::RelationNode(std::string stereotype,
                           std::string origin,
                           std::string target,
                           std::string relationName,
                           bool isInternal,
                           int line)
    : AstNode(line),
      stereotype_(std::move(stereotype)),
      origin_(std::move(origin)),
      target_(std::move(target)),
      relationName_(std::move(relationName)),
      isInternal_(isInternal) {}

void RelationNode::accept(AstVisitor& visitor) {
    visitor.visit(*this);
}

// ClassNode
ClassNode::ClassNode(std::string stereotype, std::string name, int line)
    : AstNode(line), stereotype_(std::move(stereotype)), name_(std::move(name)) {}

ClassNode::~ClassNode() {
    deletePointers(attributes_);
    deletePointers(internalRelations_);
}

void ClassNode::addParentsFrom(AstNode* parentsNode) {
    if (!parentsNode) return;
    if (auto* pl = dynamic_cast<ParentListNode*>(parentsNode)) {
        for (const auto& p : pl->getParents()) {
            parents_.push_back(p);
        }
        delete pl;
    } else {
        delete parentsNode;
    }
}

void ClassNode::addBody(AstNode* bodyNode) {
    if (!bodyNode) return;
    if (auto* blk = dynamic_cast<BlockNode*>(bodyNode)) {
        for (AstNode* item : blk->releaseChildren()) {
            if (auto* attr = dynamic_cast<AttributeNode*>(item)) {
                attributes_.push_back(attr);
            } else if (auto* rel = dynamic_cast<RelationNode*>(item)) {
                rel->setOrigin(name_);
                rel->setInternal(true);
                internalRelations_.push_back(rel);
            } else {
                delete item;
            }
        }
        delete blk;
    } else if (auto* attr = dynamic_cast<AttributeNode*>(bodyNode)) {
        attributes_.push_back(attr);
    } else if (auto* rel = dynamic_cast<RelationNode*>(bodyNode)) {
        rel->setOrigin(name_);
        rel->setInternal(true);
        internalRelations_.push_back(rel);
    } else {
        delete bodyNode;
    }
}

void ClassNode::accept(AstVisitor& visitor) {
    visitor.visit(*this);
}

// GensetNode
GensetNode::GensetNode(std::string name,
                       std::string general,
                       bool isDisjoint,
                       bool isComplete,
                       int line)
    : AstNode(line),
      name_(std::move(name)),
      general_(std::move(general)),
      isDisjoint_(isDisjoint),
      isComplete_(isComplete) {}

void GensetNode::addSpecificsFrom(AstNode* specificsNode) {
    if (!specificsNode) return;
    if (auto* sl = dynamic_cast<SpecificListNode*>(specificsNode)) {
        for (const auto& s : sl->getSpecifics()) {
            specifics_.push_back(s);
        }
        delete sl;
    } else {
        delete specificsNode;
    }
}

void GensetNode::accept(AstVisitor& visitor) {
    visitor.visit(*this);
}

// EnumNode
EnumNode::EnumNode(std::string name, int line)
    : AstNode(line), name_(std::move(name)) {}

void EnumNode::accept(AstVisitor& visitor) {
    visitor.visit(*this);
}

// DatatypeNode
DatatypeNode::DatatypeNode(std::string name, int line)
    : AstNode(line), name_(std::move(name)) {}

void DatatypeNode::accept(AstVisitor& visitor) {
    visitor.visit(*this);
}