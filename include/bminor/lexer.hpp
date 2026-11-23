#ifndef BMINOR_LEXER_HPP
#define BMINOR_LEXER_HPP

#include <cstdint>
#include <string>
#include <vector>

#include "bminor/token.hpp"

namespace bminor {

// Hand-written B-Minor scanner, acting as a DFA with one character of
// lookahead. Longest match wins; keywords are resolved after an
// identifier-shaped lexeme is matched, so they win over identifiers.
class Lexer {
public:
    Lexer(std::string source, std::string fileName);

    // Next token; unknown characters yield Invalid tokens and scanning
    // continues.
    Token next();

    // Lexes the whole input, ending with EndOfFile.
    std::vector<Token> tokenizeAll();

private:
    bool atEnd() const;
    char peek(std::size_t offset = 0) const;
    char advance();

    Token makeToken(TokenType type, std::uint32_t line, std::uint32_t column,
                    std::size_t begin);
    Token makeInvalid(std::uint32_t line, std::uint32_t column,
                      std::size_t begin, std::string message);

    Token scanIdentifier(std::uint32_t line, std::uint32_t column, std::size_t begin);
    Token scanNumber(std::uint32_t line, std::uint32_t column, std::size_t begin);
    Token scanString(std::uint32_t line, std::uint32_t column, std::size_t begin);
    Token scanCharLiteral(std::uint32_t line, std::uint32_t column, std::size_t begin);

    // Handles '/': division operator, line comment, or block comment.
    Token scanSlash(std::uint32_t line, std::uint32_t column, std::size_t begin);

    // Consumes an escape sequence after its backslash; false if malformed.
    bool consumeEscapeSequence(std::string& error);

    void skipWhitespace();

    std::string source_;
    std::string fileName_;
    std::size_t pos_ = 0;
    std::uint32_t line_ = 1;
    std::uint32_t column_ = 1;
};

} // namespace bminor

#endif // BMINOR_LEXER_HPP
