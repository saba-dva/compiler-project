#include "bminor/ast.hpp"

namespace bminor {

std::string TypeExpr::toString() const {
    switch (kind) {
        case TypeKind::Void:    return "void";
        case TypeKind::Boolean: return "boolean";
        case TypeKind::Char:    return "char";
        case TypeKind::Integer: return "integer";
        case TypeKind::String:  return "string";
        case TypeKind::Array: {
            std::string text = "array [";
            if (arraySize) text += std::to_string(*arraySize);
            text += "] ";
            text += elementType ? elementType->toString() : "<error>";
            return text;
        }
    }
    return "<unknown>";
}

const char* unaryOpName(UnaryOp op) {
    switch (op) {
        case UnaryOp::Negate:        return "-";
        case UnaryOp::Not:           return "!";
        case UnaryOp::PreIncrement:  return "++";
        case UnaryOp::PreDecrement:  return "--";
        case UnaryOp::PostIncrement: return "++ (postfix)";
        case UnaryOp::PostDecrement: return "-- (postfix)";
    }
    return "?";
}

const char* binaryOpName(BinaryOp op) {
    switch (op) {
        case BinaryOp::Add:          return "+";
        case BinaryOp::Subtract:     return "-";
        case BinaryOp::Multiply:     return "*";
        case BinaryOp::Divide:       return "/";
        case BinaryOp::Modulo:       return "%";
        case BinaryOp::Less:         return "<";
        case BinaryOp::LessEqual:    return "<=";
        case BinaryOp::Greater:      return ">";
        case BinaryOp::GreaterEqual: return ">=";
        case BinaryOp::Equal:        return "==";
        case BinaryOp::NotEqual:     return "!=";
        case BinaryOp::And:          return "&&";
        case BinaryOp::Or:           return "||";
    }
    return "?";
}

void VarDecl::accept(Visitor& v) const { v.visit(*this); }
void DeclStmt::accept(Visitor& v) const { v.visit(*this); }
void FuncDecl::accept(Visitor& v) const { v.visit(*this); }
void BlockStmt::accept(Visitor& v) const { v.visit(*this); }
void ExprStmt::accept(Visitor& v) const { v.visit(*this); }
void PrintStmt::accept(Visitor& v) const { v.visit(*this); }
void ReturnStmt::accept(Visitor& v) const { v.visit(*this); }
void IfStmt::accept(Visitor& v) const { v.visit(*this); }
void WhileStmt::accept(Visitor& v) const { v.visit(*this); }
void ForStmt::accept(Visitor& v) const { v.visit(*this); }
void IntLiteral::accept(Visitor& v) const { v.visit(*this); }
void StringLiteral::accept(Visitor& v) const { v.visit(*this); }
void CharLiteral::accept(Visitor& v) const { v.visit(*this); }
void BoolLiteral::accept(Visitor& v) const { v.visit(*this); }
void IdentifierExpr::accept(Visitor& v) const { v.visit(*this); }
void UnaryExpr::accept(Visitor& v) const { v.visit(*this); }
void BinaryExpr::accept(Visitor& v) const { v.visit(*this); }
void AssignExpr::accept(Visitor& v) const { v.visit(*this); }
void IndexExpr::accept(Visitor& v) const { v.visit(*this); }
void CallExpr::accept(Visitor& v) const { v.visit(*this); }
void ArrayLiteral::accept(Visitor& v) const { v.visit(*this); }
void NewArrayExpr::accept(Visitor& v) const { v.visit(*this); }

namespace {

class Printer : public Visitor {
public:
    explicit Printer(std::ostream& os) : os_(os) {}

    void print(const Program& program) {
        os_ << "program\n";
        ++depth_;
        for (const auto& decl : program.decls) decl->accept(*this);
        --depth_;
    }

    void visit(const VarDecl& n) override {
        indent() << "var_decl '" << n.name << "' : "
                 << (n.declaredType ? n.declaredType->toString() : "<error>") << "\n";
        ++depth_;
        if (n.initializer) {
            indent() << "initializer\n";
            ++depth_;
            n.initializer->accept(*this);
            --depth_;
        }
        --depth_;
    }

    void visit(const FuncDecl& n) override {
        indent() << "func_decl '" << n.name << "' -> "
                 << (n.returnType ? n.returnType->toString() : "<error>") << "\n";
        ++depth_;
        for (const auto& formal : n.formals) {
            indent() << "formal '" << formal.name << "' : "
                     << (formal.type ? formal.type->toString() : "<error>") << "\n";
        }
        if (n.body) n.body->accept(*this);
        --depth_;
    }

    void visit(const BlockStmt& n) override {
        indent() << "block\n";
        ++depth_;
        for (const auto& s : n.statements) s->accept(*this);
        --depth_;
    }

    void visit(const ExprStmt& n) override {
        indent() << "expr_stmt\n";
        ++depth_;
        if (n.expression) n.expression->accept(*this);
        --depth_;
    }

    void visit(const PrintStmt& n) override {
        indent() << "print_stmt\n";
        ++depth_;
        for (const auto& e : n.arguments) e->accept(*this);
        --depth_;
    }

    void visit(const ReturnStmt& n) override {
        indent() << "return_stmt\n";
        ++depth_;
        if (n.value) n.value->accept(*this);
        --depth_;
    }

    void visit(const IfStmt& n) override {
        indent() << "if_stmt\n";
        ++depth_;
        indent() << "condition\n";
        ++depth_;
        if (n.condition) n.condition->accept(*this);
        --depth_;
        indent() << "then\n";
        ++depth_;
        if (n.thenBranch) n.thenBranch->accept(*this);
        --depth_;
        if (n.elseBranch) {
            indent() << "else\n";
            ++depth_;
            n.elseBranch->accept(*this);
            --depth_;
        }
        --depth_;
    }

    void visit(const WhileStmt& n) override {
        indent() << "while_stmt\n";
        ++depth_;
        indent() << "condition\n";
        ++depth_;
        if (n.condition) n.condition->accept(*this);
        --depth_;
        indent() << "body\n";
        ++depth_;
        if (n.body) n.body->accept(*this);
        --depth_;
        --depth_;
    }

    void visit(const ForStmt& n) override {
        indent() << "for_stmt\n";
        ++depth_;
        if (n.initializer) {
            indent() << "init\n";
            ++depth_;
            n.initializer->accept(*this);
            --depth_;
        }
        if (n.condition) {
            indent() << "condition\n";
            ++depth_;
            n.condition->accept(*this);
            --depth_;
        }
        if (n.update) {
            indent() << "update\n";
            ++depth_;
            n.update->accept(*this);
            --depth_;
        }
        indent() << "body\n";
        ++depth_;
        if (n.body) n.body->accept(*this);
        --depth_;
        --depth_;
    }

    void visit(const IntLiteral& n) override {
        indent() << "int_literal " << n.value << (n.isHex ? " (hex)" : "") << "\n";
    }

    void visit(const StringLiteral& n) override {
        indent() << "string_literal \"" << n.value << "\"\n";
    }

    void visit(const CharLiteral& n) override {
        indent() << "char_literal '" << n.value << "'\n";
    }

    void visit(const BoolLiteral& n) override {
        indent() << "bool_literal " << (n.value ? "true" : "false") << "\n";
    }

    void visit(const IdentifierExpr& n) override {
        indent() << "identifier '" << n.name << "'\n";
    }

    void visit(const UnaryExpr& n) override {
        indent() << "unary_expr " << unaryOpName(n.op) << "\n";
        ++depth_;
        if (n.operand) n.operand->accept(*this);
        --depth_;
    }

    void visit(const BinaryExpr& n) override {
        indent() << "binary_expr " << binaryOpName(n.op) << "\n";
        ++depth_;
        if (n.left) n.left->accept(*this);
        if (n.right) n.right->accept(*this);
        --depth_;
    }

    void visit(const AssignExpr& n) override {
        indent() << "assign_expr\n";
        ++depth_;
        indent() << "target\n";
        ++depth_;
        if (n.target) n.target->accept(*this);
        --depth_;
        indent() << "value\n";
        ++depth_;
        if (n.value) n.value->accept(*this);
        --depth_;
        --depth_;
    }

    void visit(const IndexExpr& n) override {
        indent() << "index_expr\n";
        ++depth_;
        if (n.base) n.base->accept(*this);
        if (n.index) n.index->accept(*this);
        --depth_;
    }

    void visit(const CallExpr& n) override {
        indent() << "call_expr\n";
        ++depth_;
        if (n.callee) n.callee->accept(*this);
        for (const auto& a : n.arguments) a->accept(*this);
        --depth_;
    }

    void visit(const ArrayLiteral& n) override {
        indent() << "array_literal\n";
        ++depth_;
        for (const auto& e : n.elements) e->accept(*this);
        --depth_;
    }

    void visit(const NewArrayExpr& n) override {
        indent() << "new_array\n";
        ++depth_;
        if (n.size) n.size->accept(*this);
        if (n.fillValue) n.fillValue->accept(*this);
        --depth_;
    }

private:
    std::ostream& indent() {
        for (int i = 0; i < depth_; ++i) os_ << "  ";
        return os_;
    }

    std::ostream& os_;
    int depth_ = 0;
};

} // namespace

void printAST(const Program& program, std::ostream& os) {
    Printer printer(os);
    printer.print(program);
}

} // namespace bminor
