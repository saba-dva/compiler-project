#include "bminor/parser.hpp"

#include <algorithm>
#include <utility>

namespace bminor {
namespace {

// Turns the raw text between the quotes into the characters it denotes.
std::string processEscapes(const std::string& raw) {
    std::string out;
    out.reserve(raw.size());
    for (std::size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] != '\\' || i + 1 >= raw.size()) {
            out += raw[i];
            continue;
        }
        char c = raw[++i];
        switch (c) {
            case 'n': out += '\n'; break;
            case 't': out += '\t'; break;
            case 'r': out += '\r'; break;
            case '0': out += '\0'; break;
            case 'x': {
                auto hex = [](char d) -> int {
                    if (d >= '0' && d <= '9') return d - '0';
                    if (d >= 'a' && d <= 'f') return d - 'a' + 10;
                    if (d >= 'A' && d <= 'F') return d - 'A' + 10;
                    return 0;
                };
                int value = 0;
                for (int k = 0; k < 2 && i + 1 < raw.size(); ++k) {
                    value = value * 16 + hex(raw[++i]);
                }
                out += static_cast<char>(value);
                break;
            }
            default: out += c; break;
        }
    }
    return out;
}

// Parses an integer literal lexeme; false if the value overflows.
bool integerValue(const std::string& lexeme, std::uint64_t& out) {
    try {
        out = std::stoull(lexeme, nullptr, 0);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

} // namespace

Parser::Parser(std::vector<Token> tokens, std::string fileName)
    : tokens_(std::move(tokens)), fileName_(std::move(fileName)) {
    // Comments are tokens for the highlighter but play no role in the
    // grammar: drop them from the stream the parser consumes.
    tokens_.erase(std::remove_if(tokens_.begin(), tokens_.end(),
                                 [](const Token& t) {
                                     return t.type == TokenType::Comment;
                                 }),
                  tokens_.end());
}

const Token& Parser::peek(std::size_t offset) const {
    std::size_t index = index_ + offset;
    return index < tokens_.size() ? tokens_[index] : tokens_.back();
}

const Token& Parser::advance() {
    const Token& token = tokens_[index_];
    if (token.type != TokenType::EndOfFile) ++index_;
    return token;
}

bool Parser::check(TokenType type) const { return peek().type == type; }

bool Parser::match(TokenType type) {
    if (!check(type)) return false;
    advance();
    return true;
}

bool Parser::isAtEnd() const { return check(TokenType::EndOfFile); }

const Token& Parser::expect(TokenType type, const std::string& what) {
    if (check(type)) return advance();
    report(peek().location, "expected " + what + " but found '" + peek().lexeme + "'");
    return peek();
}

void Parser::report(const SourceLocation& where, const std::string& message) {
    diagnostics_.push_back({where, message});
}

void Parser::synchronize() {
    while (!isAtEnd()) {
        if (peek().type == TokenType::Semicolon) {
            advance(); // the ';' ends the broken statement
            return;
        }
        if (peek().type == TokenType::RightBrace) return; // end of a block
        // A plausible top-level declaration starts here ("name : ...").
        if (peek().type == TokenType::Identifier && peek(1).type == TokenType::Colon) return;
        switch (peek().type) {
            case TokenType::KeywordIf:
            case TokenType::KeywordWhile:
            case TokenType::KeywordFor:
            case TokenType::KeywordPrint:
            case TokenType::KeywordReturn:
                return; // a fresh statement starts here
            default:
                advance();
        }
    }
}

std::unique_ptr<Program> Parser::parseProgram() {
    auto program = std::make_unique<Program>();
    while (!isAtEnd()) {
        if (match(TokenType::Semicolon)) continue; // tolerate stray ';'
        auto decl = parseDeclaration();
        if (decl) {
            program->decls.push_back(std::move(decl));
        } else {
            // Unsalvageable: skip to the next plausible declaration and
            // keep parsing the rest of the file.
            synchronize();
        }
    }
    return program;
}

std::unique_ptr<Decl> Parser::parseDeclaration() {
    const Token& name = expect(TokenType::Identifier, "an identifier");
    if (name.type != TokenType::Identifier) {
        // Not a declaration start: skip this token and try again.
        advance();
        return nullptr;
    }
    expect(TokenType::Colon, "':' after '" + name.lexeme + "'");
    if (check(TokenType::KeywordFunction)) return parseFunctionRest(name);
    return parseVarDeclRest(name);
}

std::unique_ptr<VarDecl> Parser::parseVarDeclRest(const Token& name) {
    auto decl = std::make_unique<VarDecl>();
    decl->location = name.location;
    decl->name = name.lexeme;
    decl->declaredType = parseType();
    if (match(TokenType::Equal)) decl->initializer = parseExpression();
    expect(TokenType::Semicolon, "';' after declaration");
    return decl;
}

std::unique_ptr<Stmt> Parser::parseVarDeclStatement(const Token& name) {
    // In statement position the colon has not been consumed yet.
    expect(TokenType::Colon, "':' after '" + name.lexeme + "'");
    auto decl = parseVarDeclRest(name);
    auto stmt = std::make_unique<DeclStmt>();
    stmt->location = decl->location;
    stmt->declaration = std::move(decl);
    return stmt;
}

std::unique_ptr<FuncDecl> Parser::parseFunctionRest(const Token& name) {
    auto func = std::make_unique<FuncDecl>();
    func->location = name.location;
    func->name = name.lexeme;
    expect(TokenType::KeywordFunction, "the 'function' keyword");
    func->returnType = parseType();

    expect(TokenType::LeftParen, "'(' after the function return type");
    if (!check(TokenType::RightParen)) {
        do {
            FuncDecl::Formal formal;
            const Token& formalName = expect(TokenType::Identifier, "a parameter name");
            formal.location = formalName.location;
            formal.name = formalName.lexeme;
            expect(TokenType::Colon, "':' after parameter name");
            formal.type = parseType();
            func->formals.push_back(std::move(formal));
        } while (match(TokenType::Comma));
    }
    expect(TokenType::RightParen, "')' after the parameter list");
    expect(TokenType::Equal, "'=' before the function body");
    func->body = parseBlock();
    return func;
}

TypeExprPtr Parser::parseType() {
    if (match(TokenType::KeywordArray)) {
        auto type = std::make_unique<TypeExpr>();
        type->kind = TypeKind::Array;
        type->location = tokens_[index_ - 1].location;
        expect(TokenType::LeftBracket, "'[' after 'array'");
        if (check(TokenType::IntegerLiteral)) {
            std::uint64_t size = 0;
            if (!integerValue(advance().lexeme, size)) {
                report(peek().location, "array size is out of range");
            }
            type->arraySize = size;
        }
        expect(TokenType::RightBracket, "']' in array type");
        type->elementType = parseType();
        return type;
    }

    struct Primitive {
        TokenType type;
        TypeKind kind;
    };
    static const Primitive primitives[] = {
        {TokenType::KeywordBoolean, TypeKind::Boolean},
        {TokenType::KeywordChar,    TypeKind::Char},
        {TokenType::KeywordInteger, TypeKind::Integer},
        {TokenType::KeywordString,  TypeKind::String},
        {TokenType::KeywordVoid,    TypeKind::Void},
    };
    for (const Primitive& p : primitives) {
        if (match(p.type)) {
            auto type = std::make_unique<TypeExpr>();
            type->kind = p.kind;
            type->location = tokens_[index_ - 1].location;
            return type;
        }
    }

    report(peek().location, "expected a type but found '" + peek().lexeme + "'");
    // Recovery placeholder: integer keeps the declaration parseable.
    auto type = std::make_unique<TypeExpr>();
    type->kind = TypeKind::Integer;
    type->location = peek().location;
    return type;
}

std::unique_ptr<Stmt> Parser::parseStatement() {
    if (check(TokenType::LeftBrace)) return parseBlock();

    if (match(TokenType::KeywordPrint)) {
        auto print = std::make_unique<PrintStmt>();
        print->location = tokens_[index_ - 1].location;
        if (!check(TokenType::Semicolon)) {
            do {
                print->arguments.push_back(parseExpression());
            } while (match(TokenType::Comma));
        }
        expect(TokenType::Semicolon, "';' after print statement");
        return print;
    }

    if (match(TokenType::KeywordReturn)) {
        auto ret = std::make_unique<ReturnStmt>();
        ret->location = tokens_[index_ - 1].location;
        if (!check(TokenType::Semicolon)) ret->value = parseExpression();
        expect(TokenType::Semicolon, "';' after return statement");
        return ret;
    }

    if (match(TokenType::KeywordIf)) {
        auto stmt = std::make_unique<IfStmt>();
        stmt->location = tokens_[index_ - 1].location;
        expect(TokenType::LeftParen, "'(' after 'if'");
        stmt->condition = parseExpression();
        expect(TokenType::RightParen, "')' after if condition");
        stmt->thenBranch = parseStatement();
        if (match(TokenType::KeywordElse)) stmt->elseBranch = parseStatement();
        return stmt;
    }

    if (match(TokenType::KeywordWhile)) {
        auto stmt = std::make_unique<WhileStmt>();
        stmt->location = tokens_[index_ - 1].location;
        expect(TokenType::LeftParen, "'(' after 'while'");
        stmt->condition = parseExpression();
        expect(TokenType::RightParen, "')' after while condition");
        stmt->body = parseStatement();
        return stmt;
    }

    if (match(TokenType::KeywordFor)) {
        auto stmt = std::make_unique<ForStmt>();
        stmt->location = tokens_[index_ - 1].location;
        expect(TokenType::LeftParen, "'(' after 'for'");
        stmt->initializer = parseForInitializer();
        if (!check(TokenType::Semicolon)) stmt->condition = parseExpression();
        expect(TokenType::Semicolon, "';' after for condition");
        if (!check(TokenType::RightParen)) stmt->update = parseExpression();
        expect(TokenType::RightParen, "')' after for clauses");
        stmt->body = parseStatement();
        return stmt;
    }

    // A local variable declaration starts with "identifier :".
    if (check(TokenType::Identifier) && peek(1).type == TokenType::Colon) {
        const Token& name = advance();
        return parseVarDeclStatement(name);
    }

    auto stmt = std::make_unique<ExprStmt>();
    stmt->location = peek().location;
    stmt->expression = parseExpression();
    expect(TokenType::Semicolon, "';' after expression statement");
    if (!stmt->expression) return nullptr;
    return stmt;
}

std::unique_ptr<Stmt> Parser::parseForInitializer() {
    if (check(TokenType::Semicolon)) return nullptr; // empty init clause
    if (check(TokenType::Identifier) && peek(1).type == TokenType::Colon) {
        const Token& name = advance();
        return parseVarDeclStatement(name); // consumes the ';'
    }
    auto stmt = std::make_unique<ExprStmt>();
    stmt->location = peek().location;
    stmt->expression = parseExpression();
    expect(TokenType::Semicolon, "';' after for initializer");
    if (!stmt->expression) return nullptr;
    return stmt;
}

BlockPtr Parser::parseBlock() {
    auto block = std::make_unique<BlockStmt>();
    block->location = peek().location;
    expect(TokenType::LeftBrace, "'{' to start a block");
    while (!check(TokenType::RightBrace) && !isAtEnd()) {
        std::size_t before = index_;
        auto stmt = parseStatement();
        if (stmt) block->statements.push_back(std::move(stmt));
        if (index_ == before) {
            // The token cannot start a statement: skip it so the loop
            // always makes progress.
            advance();
        }
    }
    expect(TokenType::RightBrace, "'}' to close the block");
    return block;
}

std::unique_ptr<Expr> Parser::parseExpression() {
    return parseAssignment();
}

std::unique_ptr<Expr> Parser::parseAssignment() {
    auto target = parseLogicalOr();
    if (!target) return nullptr;
    if (match(TokenType::Equal)) {
        auto assign = std::make_unique<AssignExpr>();
        assign->location = target->location;
        assign->target = std::move(target);
        // Right-associative: a = b = c parses as a = (b = c).
        assign->value = parseAssignment();
        if (!assign->value) return nullptr;
        return assign;
    }
    return target;
}

std::unique_ptr<Expr> Parser::parseLogicalOr() {
    auto expr = parseLogicalAnd();
    if (!expr) return nullptr;
    while (match(TokenType::LogicalOr)) {
        auto right = parseLogicalAnd();
        if (!right) return nullptr;
        auto binary = std::make_unique<BinaryExpr>();
        binary->location = expr->location;
        binary->op = BinaryOp::Or;
        binary->left = std::move(expr);
        binary->right = std::move(right);
        expr = std::move(binary);
    }
    return expr;
}

std::unique_ptr<Expr> Parser::parseLogicalAnd() {
    auto expr = parseEquality();
    if (!expr) return nullptr;
    while (match(TokenType::LogicalAnd)) {
        auto right = parseEquality();
        if (!right) return nullptr;
        auto binary = std::make_unique<BinaryExpr>();
        binary->location = expr->location;
        binary->op = BinaryOp::And;
        binary->left = std::move(expr);
        binary->right = std::move(right);
        expr = std::move(binary);
    }
    return expr;
}

std::unique_ptr<Expr> Parser::parseEquality() {
    auto expr = parseRelational();
    if (!expr) return nullptr;
    while (true) {
        BinaryOp op;
        if (match(TokenType::EqualEqual)) {
            op = BinaryOp::Equal;
        } else if (match(TokenType::NotEqual)) {
            op = BinaryOp::NotEqual;
        } else {
            break;
        }
        auto right = parseRelational();
        if (!right) return nullptr;
        auto binary = std::make_unique<BinaryExpr>();
        binary->location = expr->location;
        binary->op = op;
        binary->left = std::move(expr);
        binary->right = std::move(right);
        expr = std::move(binary);
    }
    return expr;
}

std::unique_ptr<Expr> Parser::parseRelational() {
    auto expr = parseAdditive();
    if (!expr) return nullptr;
    while (true) {
        BinaryOp op;
        if (match(TokenType::Less)) {
            op = BinaryOp::Less;
        } else if (match(TokenType::LessEqual)) {
            op = BinaryOp::LessEqual;
        } else if (match(TokenType::Greater)) {
            op = BinaryOp::Greater;
        } else if (match(TokenType::GreaterEqual)) {
            op = BinaryOp::GreaterEqual;
        } else {
            break;
        }
        auto right = parseAdditive();
        if (!right) return nullptr;
        auto binary = std::make_unique<BinaryExpr>();
        binary->location = expr->location;
        binary->op = op;
        binary->left = std::move(expr);
        binary->right = std::move(right);
        expr = std::move(binary);
    }
    return expr;
}

std::unique_ptr<Expr> Parser::parseAdditive() {
    auto expr = parseMultiplicative();
    if (!expr) return nullptr;
    while (true) {
        BinaryOp op;
        if (match(TokenType::Plus)) {
            op = BinaryOp::Add;
        } else if (match(TokenType::Minus)) {
            op = BinaryOp::Subtract;
        } else {
            break;
        }
        auto right = parseMultiplicative();
        if (!right) return nullptr;
        auto binary = std::make_unique<BinaryExpr>();
        binary->location = expr->location;
        binary->op = op;
        binary->left = std::move(expr);
        binary->right = std::move(right);
        expr = std::move(binary);
    }
    return expr;
}

std::unique_ptr<Expr> Parser::parseMultiplicative() {
    auto expr = parseUnary();
    if (!expr) return nullptr;
    while (true) {
        BinaryOp op;
        if (match(TokenType::Star)) {
            op = BinaryOp::Multiply;
        } else if (match(TokenType::Slash)) {
            op = BinaryOp::Divide;
        } else if (match(TokenType::Percent)) {
            op = BinaryOp::Modulo;
        } else {
            break;
        }
        auto right = parseUnary();
        if (!right) return nullptr;
        auto binary = std::make_unique<BinaryExpr>();
        binary->location = expr->location;
        binary->op = op;
        binary->left = std::move(expr);
        binary->right = std::move(right);
        expr = std::move(binary);
    }
    return expr;
}

std::unique_ptr<Expr> Parser::parseUnary() {
    if (match(TokenType::Not)) {
        auto expr = std::make_unique<UnaryExpr>();
        expr->location = tokens_[index_ - 1].location;
        expr->op = UnaryOp::Not;
        expr->operand = parseUnary();
        return expr;
    }
    if (match(TokenType::Minus)) {
        auto expr = std::make_unique<UnaryExpr>();
        expr->location = tokens_[index_ - 1].location;
        expr->op = UnaryOp::Negate;
        expr->operand = parseUnary();
        if (!expr->operand) return nullptr;
        return expr;
    }
    if (match(TokenType::PlusPlus)) {
        auto expr = std::make_unique<UnaryExpr>();
        expr->location = tokens_[index_ - 1].location;
        expr->op = UnaryOp::PreIncrement;
        expr->operand = parseUnary();
        if (!expr->operand) return nullptr;
        return expr;
    }
    if (match(TokenType::MinusMinus)) {
        auto expr = std::make_unique<UnaryExpr>();
        expr->location = tokens_[index_ - 1].location;
        expr->op = UnaryOp::PreDecrement;
        expr->operand = parseUnary();
        if (!expr->operand) return nullptr;
        return expr;
    }
    return parsePostfix();
}

std::unique_ptr<Expr> Parser::parsePostfix() {
    auto expr = parsePrimary();
    if (!expr) return nullptr;
    while (true) {
        if (match(TokenType::LeftBracket)) {
            auto index = std::make_unique<IndexExpr>();
            index->location = expr->location;
            index->base = std::move(expr);
            index->index = parseExpression();
            expect(TokenType::RightBracket, "']' after index expression");
            if (!index->index) return nullptr;
            expr = std::move(index);
        } else if (match(TokenType::LeftParen)) {
            auto call = std::make_unique<CallExpr>();
            call->location = expr->location;
            call->callee = std::move(expr);
            if (!check(TokenType::RightParen)) {
                do {
                    call->arguments.push_back(parseExpression());
                } while (match(TokenType::Comma));
            }
            expect(TokenType::RightParen, "')' after the argument list");
            expr = std::move(call);
        } else if (match(TokenType::PlusPlus)) {
            auto unary = std::make_unique<UnaryExpr>();
            unary->location = expr->location;
            unary->op = UnaryOp::PostIncrement;
            unary->operand = std::move(expr);
            expr = std::move(unary);
        } else if (match(TokenType::MinusMinus)) {
            auto unary = std::make_unique<UnaryExpr>();
            unary->location = expr->location;
            unary->op = UnaryOp::PostDecrement;
            unary->operand = std::move(expr);
            expr = std::move(unary);
        } else {
            break;
        }
    }
    return expr;
}

std::unique_ptr<Expr> Parser::parsePrimary() {
    if (match(TokenType::IntegerLiteral)) {
        const Token& token = tokens_[index_ - 1];
        auto expr = std::make_unique<IntLiteral>();
        expr->location = token.location;
        expr->isHex = token.lexeme.size() > 1 && token.lexeme[1] == 'x';
        if (!integerValue(token.lexeme, expr->value)) {
            report(token.location, "integer literal '" + token.lexeme + "' is out of range");
            return nullptr;
        }
        return expr;
    }
    if (match(TokenType::StringLiteral)) {
        const Token& token = tokens_[index_ - 1];
        auto expr = std::make_unique<StringLiteral>();
        expr->location = token.location;
        expr->value = processEscapes(token.lexeme.substr(1, token.lexeme.size() - 2));
        return expr;
    }
    if (match(TokenType::CharLiteral)) {
        const Token& token = tokens_[index_ - 1];
        auto expr = std::make_unique<CharLiteral>();
        expr->location = token.location;
        std::string value = processEscapes(token.lexeme.substr(1, token.lexeme.size() - 2));
        expr->value = value.empty() ? '\0' : value[0];
        return expr;
    }
    if (match(TokenType::KeywordTrue) || match(TokenType::KeywordFalse)) {
        const Token& token = tokens_[index_ - 1];
        auto expr = std::make_unique<BoolLiteral>();
        expr->location = token.location;
        expr->value = token.type == TokenType::KeywordTrue;
        return expr;
    }
    if (match(TokenType::Identifier)) {
        const Token& token = tokens_[index_ - 1];
        auto expr = std::make_unique<IdentifierExpr>();
        expr->location = token.location;
        expr->name = token.lexeme;
        return expr;
    }
    if (match(TokenType::LeftParen)) {
        auto expr = parseExpression();
        expect(TokenType::RightParen, "')' after parenthesized expression");
        return expr;
    }
    if (match(TokenType::LeftBrace)) {
        // Array literal: { e1, e2, ... }
        auto expr = std::make_unique<ArrayLiteral>();
        expr->location = tokens_[index_ - 1].location;
        if (!check(TokenType::RightBrace)) {
            do {
                auto element = parseExpression();
                if (!element) return nullptr;
                expr->elements.push_back(std::move(element));
            } while (match(TokenType::Comma));
        }
        expect(TokenType::RightBrace, "'}' after array literal");
        return expr;
    }
    if (match(TokenType::LeftBracket)) {
        // Array constructor: [ n ] e
        auto expr = std::make_unique<NewArrayExpr>();
        expr->location = tokens_[index_ - 1].location;
        const Token& size = expect(TokenType::IntegerLiteral, "the array size");
        if (size.type == TokenType::IntegerLiteral) {
            auto literal = std::make_unique<IntLiteral>();
            literal->location = size.location;
            literal->isHex = size.lexeme.size() > 1 && size.lexeme[1] == 'x';
            if (!integerValue(size.lexeme, literal->value)) {
                report(size.location, "integer literal '" + size.lexeme + "' is out of range");
                return nullptr;
            }
            expr->size = std::move(literal);
        }
        expect(TokenType::RightBracket, "']' after the array size");
        expr->fillValue = parseExpression();
        if (!expr->fillValue) return nullptr;
        return expr;
    }

    report(peek().location, "expected an expression but found '" + peek().lexeme + "'");
    return nullptr;
}

} // namespace bminor
