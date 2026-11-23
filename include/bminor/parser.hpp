#ifndef BMINOR_PARSER_HPP
#define BMINOR_PARSER_HPP

#include <memory>
#include <string>
#include <vector>

#include "bminor/ast.hpp"
#include "bminor/token.hpp"

namespace bminor {

// A syntax error found while parsing; the parser collects as many as it can.
struct Diagnostic {
    SourceLocation location;
    std::string message;
};

// Recursive-descent parser for the B-Minor grammar in docs/report.tex
// (section 3): one function per non-terminal, expressions as a precedence
// chain so that no left recursion is needed.
class Parser {
public:
    Parser(std::vector<Token> tokens, std::string fileName);

    std::unique_ptr<Program> parseProgram();
    const std::vector<Diagnostic>& diagnostics() const { return diagnostics_; }

private:
    // -- token stream helpers ------------------------------------------------
    const Token& peek(std::size_t offset = 0) const;
    const Token& advance();
    bool check(TokenType type) const;
    bool match(TokenType type);
    bool isAtEnd() const;
    const Token& expect(TokenType type, const std::string& what);
    void report(const SourceLocation& where, const std::string& message);

    // Panic-mode recovery: discard tokens until a synchronization point
    // (';' consumed, '}' or a statement/declaration start left in place).
    void synchronize();

    // -- grammar -------------------------------------------------------------
    std::unique_ptr<Decl> parseDeclaration();
    std::unique_ptr<VarDecl> parseVarDeclRest(const Token& name);
    std::unique_ptr<Stmt> parseVarDeclStatement(const Token& name);
    std::unique_ptr<FuncDecl> parseFunctionRest(const Token& name);
    TypeExprPtr parseType();

    std::unique_ptr<Stmt> parseStatement();
    BlockPtr parseBlock();
    std::unique_ptr<Stmt> parseForInitializer();

    std::unique_ptr<Expr> parseExpression();
    std::unique_ptr<Expr> parseAssignment();
    std::unique_ptr<Expr> parseLogicalOr();
    std::unique_ptr<Expr> parseLogicalAnd();
    std::unique_ptr<Expr> parseEquality();
    std::unique_ptr<Expr> parseRelational();
    std::unique_ptr<Expr> parseAdditive();
    std::unique_ptr<Expr> parseMultiplicative();
    std::unique_ptr<Expr> parseUnary();
    std::unique_ptr<Expr> parsePostfix();
    std::unique_ptr<Expr> parsePrimary();

    std::vector<Token> tokens_;
    std::size_t index_ = 0;
    std::string fileName_;
    std::vector<Diagnostic> diagnostics_;
};

} // namespace bminor

#endif // BMINOR_PARSER_HPP
