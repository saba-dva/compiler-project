#include "bminor/highlighter.hpp"

#include <utility>

namespace bminor {
namespace {

// AST traversal that re-categorizes identifiers: names of functions
// (declarations and call sites) and names of declared variables.
class CategoryRefiner : public Visitor {
public:
    explicit CategoryRefiner(Highlighter& owner) : owner_(owner) {}

    void visit(const FuncDecl& decl) override {
        owner_.markName(decl.location, HighlightCategory::FunctionName);
        Visitor::visit(decl);
    }

    void visit(const VarDecl& decl) override {
        owner_.markName(decl.location, HighlightCategory::VariableName);
        Visitor::visit(decl);
    }

    void visit(const CallExpr& call) override {
        if (auto* callee = dynamic_cast<const IdentifierExpr*>(call.callee.get())) {
            owner_.markName(callee->location, HighlightCategory::FunctionName);
        }
        Visitor::visit(call);
    }

private:
    Highlighter& owner_;
};

const char* ansiEscape(HighlightCategory category) {
    switch (category) {
        case HighlightCategory::Keyword:        return "\x1b[0;35m"; // magenta
        case HighlightCategory::BuiltinType:    return "\x1b[0;36m"; // cyan
        case HighlightCategory::IntegerLiteral: return "\x1b[0;33m"; // yellow
        case HighlightCategory::StringLiteral:  return "\x1b[0;32m"; // green
        case HighlightCategory::CharLiteral:    return "\x1b[0;32m"; // green
        case HighlightCategory::BoolLiteral:    return "\x1b[0;35m"; // magenta
        case HighlightCategory::Comment:        return "\x1b[0;90m"; // bright black
        case HighlightCategory::Operator:       return "\x1b[0;91m"; // bright red
        case HighlightCategory::Punctuation:    return "\x1b[0m";    // default
        case HighlightCategory::FunctionName:   return "\x1b[1;34m"; // bold blue
        case HighlightCategory::VariableName:   return "\x1b[0m";    // default
        case HighlightCategory::Invalid:        return "\x1b[1;41m"; // bold on red
        case HighlightCategory::Plain:          return "\x1b[0m";
    }
    return "\x1b[0m";
}

} // namespace

Highlighter::Highlighter(const std::vector<Token>& tokens, const Program* ast)
    : tokens_(tokens), ast_(ast) {
    classifyTokens();
    if (ast_) refineWithAST();
}

void Highlighter::classifyTokens() {
    categories_.reserve(tokens_.size());
    for (const Token& token : tokens_) {
        HighlightCategory category;
        switch (token.type) {
            case TokenType::Identifier:     category = HighlightCategory::VariableName; break;
            case TokenType::IntegerLiteral: category = HighlightCategory::IntegerLiteral; break;
            case TokenType::StringLiteral:  category = HighlightCategory::StringLiteral; break;
            case TokenType::CharLiteral:    category = HighlightCategory::CharLiteral; break;
            case TokenType::Comment:        category = HighlightCategory::Comment; break;
            case TokenType::Invalid:        category = HighlightCategory::Invalid; break;
            case TokenType::EndOfFile:      category = HighlightCategory::Plain; break;
            default:
                if (isKeywordType(token.type)) {
                    switch (token.type) {
                        case TokenType::KeywordBoolean:
                        case TokenType::KeywordChar:
                        case TokenType::KeywordInteger:
                        case TokenType::KeywordString:
                        case TokenType::KeywordVoid:
                        case TokenType::KeywordArray:
                            category = HighlightCategory::BuiltinType;
                            break;
                        default:
                            category = HighlightCategory::Keyword;
                            break;
                    }
                } else if (isOperatorType(token.type)) {
                    category = HighlightCategory::Operator;
                } else {
                    category = HighlightCategory::Punctuation;
                }
                break;
        }
        categories_.push_back(category);
    }
}

void Highlighter::refineWithAST() {
    CategoryRefiner refiner(*this);
    for (const auto& decl : ast_->decls) decl->accept(refiner);
}

void Highlighter::markName(const SourceLocation& location, HighlightCategory category) {
    for (std::size_t i = 0; i < tokens_.size(); ++i) {
        const Token& token = tokens_[i];
        if (token.type == TokenType::Identifier &&
            token.location.file == location.file &&
            token.location.line == location.line &&
            token.location.column == location.column) {
            categories_[i] = category;
            return;
        }
    }
}

std::string Highlighter::toANSI(const std::string& source) const {
    std::string out;
    out.reserve(source.size() + tokens_.size() * 12);
    std::size_t cursor = 0;
    for (std::size_t i = 0; i < tokens_.size(); ++i) {
        const Token& token = tokens_[i];
        if (token.type == TokenType::EndOfFile) break;
        out.append(source, cursor, token.offset - cursor);
        out.append(ansiEscape(categories_[i]));
        out.append(token.lexeme);
        out.append("\x1b[0m");
        cursor = token.offset + token.lexeme.size();
    }
    out.append(source, cursor, std::string::npos);
    return out;
}

} // namespace bminor
