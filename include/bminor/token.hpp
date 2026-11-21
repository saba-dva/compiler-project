#ifndef BMINOR_TOKEN_HPP
#define BMINOR_TOKEN_HPP

#include <cstddef>
#include <cstdint>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>

#include "bminor/location.hpp"

namespace bminor {

enum class TokenType : std::uint8_t {
    // names and literals
    Identifier,
    IntegerLiteral,
    StringLiteral,
    CharLiteral,

    // keywords
    KeywordArray,
    KeywordBoolean,
    KeywordChar,
    KeywordElse,
    KeywordFalse,
    KeywordFor,
    KeywordFunction,
    KeywordIf,
    KeywordInteger,
    KeywordPrint,
    KeywordReturn,
    KeywordString,
    KeywordTrue,
    KeywordVoid,
    KeywordWhile,

    // operators
    Plus,
    Minus,
    Star,
    Slash,
    Percent,
    Less,
    LessEqual,
    Greater,
    GreaterEqual,
    Equal,
    EqualEqual,
    NotEqual,
    LogicalAnd,
    LogicalOr,
    Not,
    PlusPlus,
    MinusMinus,

    // delimiters
    Semicolon,
    Colon,
    Comma,
    LeftBracket,
    RightBracket,
    LeftParen,
    RightParen,
    LeftBrace,
    RightBrace,

    // special
    Comment,
    Invalid,
    EndOfFile
};

struct Token {
    TokenType type;
    std::string lexeme;      // exact substring of the source
    SourceLocation location; // file:line:column of the first character
    std::size_t offset = 0;  // byte offset into the source buffer
    std::string error;       // set for Invalid tokens
};

const char* tokenTypeName(TokenType type);
bool isKeywordType(TokenType type);
bool isOperatorType(TokenType type);

// Returns the token type of a keyword spelling, or nullopt if not a keyword.
std::optional<TokenType> keywordTokenType(std::string_view spelling);

std::ostream& operator<<(std::ostream& os, const Token& token);

} // namespace bminor

#endif // BMINOR_TOKEN_HPP
