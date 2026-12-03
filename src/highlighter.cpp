#include "bminor/highlighter.hpp"

#include <sstream>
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

const char* cssClass(HighlightCategory category) {
    switch (category) {
        case HighlightCategory::Keyword:        return "kw";
        case HighlightCategory::BuiltinType:    return "type";
        case HighlightCategory::IntegerLiteral: return "int";
        case HighlightCategory::StringLiteral:  return "str";
        case HighlightCategory::CharLiteral:    return "chr";
        case HighlightCategory::BoolLiteral:    return "kw";
        case HighlightCategory::Comment:        return "com";
        case HighlightCategory::Operator:       return "op";
        case HighlightCategory::Punctuation:    return "punct";
        case HighlightCategory::FunctionName:   return "func";
        case HighlightCategory::VariableName:   return "var";
        case HighlightCategory::Invalid:        return "err";
        case HighlightCategory::Plain:          return "";
    }
    return "";
}

std::string escapeHTML(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    for (char c : text) {
        switch (c) {
            case '&':  out += "&amp;";  break;
            case '<':  out += "&lt;";   break;
            case '>':  out += "&gt;";   break;
            default:   out += c;        break;
        }
    }
    return out;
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

std::string Highlighter::toHTML(const std::string& source) const {
    std::ostringstream out;
    out << "<!DOCTYPE html>\n"
        << "<html lang=\"en\">\n"
        << "<head>\n"
        << "<meta charset=\"utf-8\">\n"
        << "<title>B-Minor source</title>\n"
        << "<style>\n"
        << "body { background: #1e1e1e; margin: 2em; }\n"
        << "pre.bminor {\n"
        << "  color: #d4d4d4; background: #1e1e1e;\n"
        << "  font-family: Menlo, Consolas, monospace; font-size: 14px;\n"
        << "  line-height: 1.5; border: 1px solid #333; border-radius: 6px;\n"
        << "  padding: 1em; overflow-x: auto;\n"
        << "}\n"
        << ".kw    { color: #c586c0; }\n"
        << ".type  { color: #4ec9b0; }\n"
        << ".int   { color: #b5cea8; }\n"
        << ".str   { color: #ce9178; }\n"
        << ".chr   { color: #ce9178; }\n"
        << ".com   { color: #6a9955; font-style: italic; }\n"
        << ".op    { color: #d4d4d4; }\n"
        << ".punct { color: #d4d4d4; }\n"
        << ".func  { color: #dcdcaa; }\n"
        << ".var   { color: #9cdcfe; }\n"
        << ".err   { color: #f44747; background: #5a1d1d; }\n"
        << "</style>\n"
        << "</head>\n"
        << "<body>\n"
        << "<pre class=\"bminor\">";

    std::size_t cursor = 0;
    for (std::size_t i = 0; i < tokens_.size(); ++i) {
        const Token& token = tokens_[i];
        if (token.type == TokenType::EndOfFile) break;
        out << escapeHTML(source.substr(cursor, token.offset - cursor));
        const char* css = cssClass(categories_[i]);
        if (css[0] != '\0') out << "<span class=\"" << css << "\">";
        out << escapeHTML(token.lexeme);
        if (css[0] != '\0') out << "</span>";
        cursor = token.offset + token.lexeme.size();
    }
    out << escapeHTML(source.substr(cursor));

    out << "</pre>\n</body>\n</html>\n";
    return out.str();
}

} // namespace bminor
