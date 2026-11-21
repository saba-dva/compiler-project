#include "bminor/token.hpp"

#include <unordered_map>

namespace bminor {

const char* tokenTypeName(TokenType type) {
    switch (type) {
        case TokenType::Identifier:     return "IDENT";
        case TokenType::IntegerLiteral: return "INT";
        case TokenType::StringLiteral:  return "STRING";
        case TokenType::CharLiteral:    return "CHAR";

        case TokenType::KeywordArray:    return "KW(array)";
        case TokenType::KeywordBoolean:  return "KW(boolean)";
        case TokenType::KeywordChar:     return "KW(char)";
        case TokenType::KeywordElse:     return "KW(else)";
        case TokenType::KeywordFalse:    return "KW(false)";
        case TokenType::KeywordFor:      return "KW(for)";
        case TokenType::KeywordFunction: return "KW(function)";
        case TokenType::KeywordIf:       return "KW(if)";
        case TokenType::KeywordInteger:  return "KW(integer)";
        case TokenType::KeywordPrint:    return "KW(print)";
        case TokenType::KeywordReturn:   return "KW(return)";
        case TokenType::KeywordString:   return "KW(string)";
        case TokenType::KeywordTrue:     return "KW(true)";
        case TokenType::KeywordVoid:     return "KW(void)";
        case TokenType::KeywordWhile:    return "KW(while)";

        case TokenType::Plus:         return "OP(+)";
        case TokenType::Minus:        return "OP(-)";
        case TokenType::Star:         return "OP(*)";
        case TokenType::Slash:        return "OP(/)";
        case TokenType::Percent:      return "OP(%)";
        case TokenType::Less:         return "OP(<)";
        case TokenType::LessEqual:    return "OP(<=)";
        case TokenType::Greater:      return "OP(>)";
        case TokenType::GreaterEqual: return "OP(>=)";
        case TokenType::Equal:        return "OP(=)";
        case TokenType::EqualEqual:   return "OP(==)";
        case TokenType::NotEqual:     return "OP(!=)";
        case TokenType::LogicalAnd:   return "OP(&&)";
        case TokenType::LogicalOr:    return "OP(||)";
        case TokenType::Not:          return "OP(!)";
        case TokenType::PlusPlus:     return "OP(++)";
        case TokenType::MinusMinus:   return "OP(--)";

        case TokenType::Semicolon:    return "PUNCT(;)";
        case TokenType::Colon:        return "PUNCT(:)";
        case TokenType::Comma:        return "PUNCT(,)";
        case TokenType::LeftBracket:  return "PUNCT([)";
        case TokenType::RightBracket: return "PUNCT(])";
        case TokenType::LeftParen:    return "PUNCT(()";
        case TokenType::RightParen:   return "PUNCT())";
        case TokenType::LeftBrace:    return "PUNCT({)";
        case TokenType::RightBrace:   return "PUNCT(})";

        case TokenType::Comment:   return "COMMENT";
        case TokenType::Invalid:   return "INVALID";
        case TokenType::EndOfFile: return "EOF";
    }
    return "UNKNOWN";
}

bool isKeywordType(TokenType type) {
    return type >= TokenType::KeywordArray && type <= TokenType::KeywordWhile;
}

bool isOperatorType(TokenType type) {
    return type >= TokenType::Plus && type <= TokenType::MinusMinus;
}

std::optional<TokenType> keywordTokenType(std::string_view spelling) {
    static const std::unordered_map<std::string_view, TokenType> keywords = {
        {"array",    TokenType::KeywordArray},
        {"boolean",  TokenType::KeywordBoolean},
        {"char",     TokenType::KeywordChar},
        {"else",     TokenType::KeywordElse},
        {"false",    TokenType::KeywordFalse},
        {"for",      TokenType::KeywordFor},
        {"function", TokenType::KeywordFunction},
        {"if",       TokenType::KeywordIf},
        {"integer",  TokenType::KeywordInteger},
        {"print",    TokenType::KeywordPrint},
        {"return",   TokenType::KeywordReturn},
        {"string",   TokenType::KeywordString},
        {"true",     TokenType::KeywordTrue},
        {"void",     TokenType::KeywordVoid},
        {"while",    TokenType::KeywordWhile},
    };
    auto it = keywords.find(spelling);
    if (it == keywords.end()) return std::nullopt;
    return it->second;
}

std::ostream& operator<<(std::ostream& os, const Token& token) {
    os << tokenTypeName(token.type) << " '" << token.lexeme << "' @ " << token.location;
    if (!token.error.empty()) os << " [error: " << token.error << "]";
    return os;
}

} // namespace bminor
