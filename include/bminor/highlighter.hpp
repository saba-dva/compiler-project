#ifndef BMINOR_HIGHLIGHTER_HPP
#define BMINOR_HIGHLIGHTER_HPP

#include <string>
#include <vector>

#include "bminor/ast.hpp"
#include "bminor/token.hpp"

namespace bminor {

enum class HighlightCategory : std::uint8_t {
    Keyword,        // if, while, return, print, ...
    BuiltinType,    // integer, string, boolean, char, void, array
    IntegerLiteral,
    StringLiteral,
    CharLiteral,
    BoolLiteral,
    Comment,
    Operator,
    Punctuation,
    FunctionName,   // from the AST: declarations and call sites
    VariableName,   // every other identifier
    Invalid,
    Plain
};

// Classifies tokens and renders the source. The AST pass is what tells a
// function name apart from a variable name, which a token-level highlighter
// cannot do.
class Highlighter {
public:
    Highlighter(const std::vector<Token>& tokens, const Program* ast);

    const std::vector<HighlightCategory>& categories() const { return categories_; }

    // Reproduces the original source exactly, with ANSI escape codes around
    // each token.
    std::string toANSI(const std::string& source) const;

    // Standalone HTML page: a <pre> block with classed <span> tokens and an
    // embedded stylesheet; no JavaScript.
    std::string toHTML(const std::string& source) const;

    // Re-categorizes an identifier token at the given location; used by the
    // AST refinement pass.
    void markName(const SourceLocation& location, HighlightCategory category);

private:
    void classifyTokens();
    void refineWithAST();

    const std::vector<Token>& tokens_;
    const Program* ast_;
    std::vector<HighlightCategory> categories_;
};

} // namespace bminor

#endif // BMINOR_HIGHLIGHTER_HPP
