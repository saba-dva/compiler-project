#ifndef BMINOR_AST_HPP
#define BMINOR_AST_HPP

#include <cstdint>
#include <memory>
#include <optional>
#include <ostream>
#include <string>
#include <vector>

#include "bminor/location.hpp"

namespace bminor {

// ---------------------------------------------------------------------------
// Types
// ---------------------------------------------------------------------------

enum class TypeKind : std::uint8_t { Void, Boolean, Char, Integer, String, Array };

// The syntactic form of a type, e.g. "integer" or "array [10] integer";
// resolved into a real type system by the semantic phase.
struct TypeExpr {
    TypeKind kind;
    SourceLocation location;
    std::unique_ptr<TypeExpr> elementType;  // Array only
    std::optional<std::uint64_t> arraySize; // Array only; empty for []

    bool isArray() const { return kind == TypeKind::Array; }
    std::string toString() const;
};
using TypeExprPtr = std::unique_ptr<TypeExpr>;

// ---------------------------------------------------------------------------
// Nodes
// ---------------------------------------------------------------------------

class Visitor;

// Every node carries its source location; `type` starts null and is filled
// in by semantic analysis.
struct Node {
    SourceLocation location;
    const TypeExpr* type = nullptr;
    virtual ~Node() = default;
    virtual void accept(Visitor& visitor) const = 0;
};

struct Expr;
struct Stmt;

using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;
using BlockPtr = std::unique_ptr<struct BlockStmt>;

// -- declarations -----------------------------------------------------------

struct Decl : Node {};

struct VarDecl : Decl {
    std::string name;
    TypeExprPtr declaredType;
    ExprPtr initializer;
    void accept(Visitor& visitor) const override;
};

struct FuncDecl : Decl {
    struct Formal {
        std::string name;
        TypeExprPtr type;
        SourceLocation location;
    };
    std::string name;
    TypeExprPtr returnType;
    std::vector<Formal> formals;
    BlockPtr body;
    void accept(Visitor& visitor) const override;
};

struct Program {
    std::vector<std::unique_ptr<Decl>> decls;
};

// -- statements -------------------------------------------------------------

struct Stmt : Node {};

// A local variable declaration in statement position; wraps VarDecl because
// declarations and expressions cannot both derive from Stmt without a
// diamond.
struct DeclStmt : Stmt {
    std::unique_ptr<VarDecl> declaration;
    void accept(Visitor& visitor) const override;
};

struct BlockStmt : Stmt {
    std::vector<StmtPtr> statements;
    void accept(Visitor& visitor) const override;
};

struct ExprStmt : Stmt {
    ExprPtr expression;
    void accept(Visitor& visitor) const override;
};

struct PrintStmt : Stmt {
    std::vector<ExprPtr> arguments;
    void accept(Visitor& visitor) const override;
};

struct ReturnStmt : Stmt {
    ExprPtr value; // null for "return;"
    void accept(Visitor& visitor) const override;
};

struct IfStmt : Stmt {
    ExprPtr condition;
    StmtPtr thenBranch;
    StmtPtr elseBranch; // null if absent
    void accept(Visitor& visitor) const override;
};

struct WhileStmt : Stmt {
    ExprPtr condition;
    StmtPtr body;
    void accept(Visitor& visitor) const override;
};

// for ( init ; condition ; update ) body; every clause but body is optional.
// `initializer` is a DeclStmt or an ExprStmt.
struct ForStmt : Stmt {
    StmtPtr initializer;
    ExprPtr condition;
    ExprPtr update;
    StmtPtr body;
    void accept(Visitor& visitor) const override;
};

// -- expressions ------------------------------------------------------------

struct Expr : Node {};

enum class UnaryOp : std::uint8_t {
    Negate, Not, PreIncrement, PreDecrement, PostIncrement, PostDecrement
};
const char* unaryOpName(UnaryOp op);

enum class BinaryOp : std::uint8_t {
    Add, Subtract, Multiply, Divide, Modulo,
    Less, LessEqual, Greater, GreaterEqual,
    Equal, NotEqual, And, Or
};
const char* binaryOpName(BinaryOp op);

struct IntLiteral : Expr {
    std::uint64_t value = 0;
    bool isHex = false;
    void accept(Visitor& visitor) const override;
};

struct StringLiteral : Expr {
    std::string value; // escapes already processed
    void accept(Visitor& visitor) const override;
};

struct CharLiteral : Expr {
    char value = '\0';
    void accept(Visitor& visitor) const override;
};

struct BoolLiteral : Expr {
    bool value = false;
    void accept(Visitor& visitor) const override;
};

struct IdentifierExpr : Expr {
    std::string name;
    void accept(Visitor& visitor) const override;
};

struct UnaryExpr : Expr {
    UnaryOp op;
    ExprPtr operand;
    void accept(Visitor& visitor) const override;
};

struct BinaryExpr : Expr {
    BinaryOp op;
    ExprPtr left;
    ExprPtr right;
    void accept(Visitor& visitor) const override;
};

struct AssignExpr : Expr {
    ExprPtr target;
    ExprPtr value;
    void accept(Visitor& visitor) const override;
};

struct IndexExpr : Expr {
    ExprPtr base;
    ExprPtr index;
    void accept(Visitor& visitor) const override;
};

struct CallExpr : Expr {
    ExprPtr callee;
    std::vector<ExprPtr> arguments;
    void accept(Visitor& visitor) const override;
};

// { e1, e2, ... }
struct ArrayLiteral : Expr {
    std::vector<ExprPtr> elements;
    void accept(Visitor& visitor) const override;
};

// [ n ] e: array of n elements, each initialized to e
struct NewArrayExpr : Expr {
    ExprPtr size;
    ExprPtr fillValue;
    void accept(Visitor& visitor) const override;
};

// ---------------------------------------------------------------------------
// Visitor
// ---------------------------------------------------------------------------

// Default visits recurse into children; subclasses override only the node
// kinds they care about and call Visitor::visit to keep traversing.
class Visitor {
public:
    virtual ~Visitor() = default;

    virtual void visit(const VarDecl& n) { if (n.initializer) n.initializer->accept(*this); }
    virtual void visit(const DeclStmt& n) { if (n.declaration) n.declaration->accept(*this); }
    virtual void visit(const FuncDecl& n) { if (n.body) n.body->accept(*this); }
    virtual void visit(const BlockStmt& n) { for (const auto& s : n.statements) s->accept(*this); }
    virtual void visit(const ExprStmt& n) { if (n.expression) n.expression->accept(*this); }
    virtual void visit(const PrintStmt& n) { for (const auto& e : n.arguments) e->accept(*this); }
    virtual void visit(const ReturnStmt& n) { if (n.value) n.value->accept(*this); }
    virtual void visit(const IfStmt& n) {
        if (n.condition) n.condition->accept(*this);
        if (n.thenBranch) n.thenBranch->accept(*this);
        if (n.elseBranch) n.elseBranch->accept(*this);
    }
    virtual void visit(const WhileStmt& n) {
        if (n.condition) n.condition->accept(*this);
        if (n.body) n.body->accept(*this);
    }
    virtual void visit(const ForStmt& n) {
        if (n.initializer) n.initializer->accept(*this);
        if (n.condition) n.condition->accept(*this);
        if (n.update) n.update->accept(*this);
        if (n.body) n.body->accept(*this);
    }
    virtual void visit(const IntLiteral&) {}
    virtual void visit(const StringLiteral&) {}
    virtual void visit(const CharLiteral&) {}
    virtual void visit(const BoolLiteral&) {}
    virtual void visit(const IdentifierExpr&) {}
    virtual void visit(const UnaryExpr& n) { if (n.operand) n.operand->accept(*this); }
    virtual void visit(const BinaryExpr& n) {
        if (n.left) n.left->accept(*this);
        if (n.right) n.right->accept(*this);
    }
    virtual void visit(const AssignExpr& n) {
        if (n.target) n.target->accept(*this);
        if (n.value) n.value->accept(*this);
    }
    virtual void visit(const IndexExpr& n) {
        if (n.base) n.base->accept(*this);
        if (n.index) n.index->accept(*this);
    }
    virtual void visit(const CallExpr& n) {
        if (n.callee) n.callee->accept(*this);
        for (const auto& a : n.arguments) a->accept(*this);
    }
    virtual void visit(const ArrayLiteral& n) { for (const auto& e : n.elements) e->accept(*this); }
    virtual void visit(const NewArrayExpr& n) {
        if (n.size) n.size->accept(*this);
        if (n.fillValue) n.fillValue->accept(*this);
    }
};

// Indented, human-readable dump of the tree (used by `bminor parse`).
void printAST(const Program& program, std::ostream& os);

} // namespace bminor

#endif // BMINOR_AST_HPP
