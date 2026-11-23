#include "bminor/lexer.hpp"

#include <cctype>
#include <utility>

namespace bminor {
namespace {

bool isIdentifierStart(char c) {
    return std::isalpha(static_cast<unsigned char>(c)) || c == '_';
}

bool isIdentifierChar(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
}

bool isDecimalDigit(char c) { return c >= '0' && c <= '9'; }

bool isHexDigit(char c) { return std::isxdigit(static_cast<unsigned char>(c)); }

} // namespace

Lexer::Lexer(std::string source, std::string fileName)
    : source_(std::move(source)), fileName_(std::move(fileName)) {}

std::vector<Token> Lexer::tokenizeAll() {
    std::vector<Token> tokens;
    while (true) {
        Token token = next();
        bool isLast = token.type == TokenType::EndOfFile;
        tokens.push_back(std::move(token));
        if (isLast) break;
    }
    return tokens;
}

bool Lexer::atEnd() const { return pos_ >= source_.size(); }

char Lexer::peek(std::size_t offset) const {
    std::size_t index = pos_ + offset;
    return index < source_.size() ? source_[index] : '\0';
}

char Lexer::advance() {
    char c = source_[pos_++];
    if (c == '\n') {
        ++line_;
        column_ = 1;
    } else {
        ++column_;
    }
    return c;
}

Token Lexer::makeToken(TokenType type, std::uint32_t line, std::uint32_t column,
                       std::size_t begin) {
    Token token;
    token.type = type;
    token.lexeme = source_.substr(begin, pos_ - begin);
    token.location = SourceLocation(fileName_, line, column);
    token.offset = begin;
    return token;
}

Token Lexer::makeInvalid(std::uint32_t line, std::uint32_t column,
                         std::size_t begin, std::string message) {
    Token token = makeToken(TokenType::Invalid, line, column, begin);
    token.error = std::move(message);
    return token;
}

void Lexer::skipWhitespace() {
    while (!atEnd()) {
        char c = peek();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance();
        } else {
            break;
        }
    }
}

Token Lexer::next() {
    skipWhitespace();

    std::uint32_t startLine = line_;
    std::uint32_t startColumn = column_;
    std::size_t begin = pos_;

    if (atEnd()) return makeToken(TokenType::EndOfFile, startLine, startColumn, begin);

    char c = peek();

    if (isIdentifierStart(c)) return scanIdentifier(startLine, startColumn, begin);
    if (isDecimalDigit(c)) return scanNumber(startLine, startColumn, begin);

    // Two-character operator forms are tried first: longest match wins.
    switch (c) {
        case '+':
            advance();
            if (peek() == '+') { advance(); return makeToken(TokenType::PlusPlus, startLine, startColumn, begin); }
            return makeToken(TokenType::Plus, startLine, startColumn, begin);
        case '-':
            advance();
            if (peek() == '-') { advance(); return makeToken(TokenType::MinusMinus, startLine, startColumn, begin); }
            return makeToken(TokenType::Minus, startLine, startColumn, begin);
        case '*':
            advance();
            return makeToken(TokenType::Star, startLine, startColumn, begin);
        case '/':
            return scanSlash(startLine, startColumn, begin);
        case '%':
            advance();
            return makeToken(TokenType::Percent, startLine, startColumn, begin);
        case '<':
            advance();
            if (peek() == '=') { advance(); return makeToken(TokenType::LessEqual, startLine, startColumn, begin); }
            return makeToken(TokenType::Less, startLine, startColumn, begin);
        case '>':
            advance();
            if (peek() == '=') { advance(); return makeToken(TokenType::GreaterEqual, startLine, startColumn, begin); }
            return makeToken(TokenType::Greater, startLine, startColumn, begin);
        case '=':
            advance();
            if (peek() == '=') { advance(); return makeToken(TokenType::EqualEqual, startLine, startColumn, begin); }
            return makeToken(TokenType::Equal, startLine, startColumn, begin);
        case '!':
            advance();
            if (peek() == '=') { advance(); return makeToken(TokenType::NotEqual, startLine, startColumn, begin); }
            return makeToken(TokenType::Not, startLine, startColumn, begin);
        case '&':
            advance();
            if (peek() == '&') { advance(); return makeToken(TokenType::LogicalAnd, startLine, startColumn, begin); }
            return makeInvalid(startLine, startColumn, begin,
                               "unexpected character '&' (did you mean '&&'?)");
        case '|':
            advance();
            if (peek() == '|') { advance(); return makeToken(TokenType::LogicalOr, startLine, startColumn, begin); }
            return makeInvalid(startLine, startColumn, begin,
                               "unexpected character '|' (did you mean '||'?)");

        case ';': advance(); return makeToken(TokenType::Semicolon, startLine, startColumn, begin);
        case ':': advance(); return makeToken(TokenType::Colon, startLine, startColumn, begin);
        case ',': advance(); return makeToken(TokenType::Comma, startLine, startColumn, begin);
        case '[': advance(); return makeToken(TokenType::LeftBracket, startLine, startColumn, begin);
        case ']': advance(); return makeToken(TokenType::RightBracket, startLine, startColumn, begin);
        case '(': advance(); return makeToken(TokenType::LeftParen, startLine, startColumn, begin);
        case ')': advance(); return makeToken(TokenType::RightParen, startLine, startColumn, begin);
        case '{': advance(); return makeToken(TokenType::LeftBrace, startLine, startColumn, begin);
        case '}': advance(); return makeToken(TokenType::RightBrace, startLine, startColumn, begin);

        case '"':
            return scanString(startLine, startColumn, begin);
        case '\'':
            return scanCharLiteral(startLine, startColumn, begin);

        default:
            break;
    }

    // Unknown character: emit Invalid and keep going.
    advance();
    std::string message = "unexpected character '";
    message += c;
    message += "'";
    return makeInvalid(startLine, startColumn, begin, std::move(message));
}

Token Lexer::scanIdentifier(std::uint32_t line, std::uint32_t column, std::size_t begin) {
    while (isIdentifierChar(peek())) advance();
    Token token = makeToken(TokenType::Identifier, line, column, begin);
    // Keyword-before-identifier priority.
    if (auto keyword = keywordTokenType(token.lexeme)) token.type = *keyword;
    return token;
}

Token Lexer::scanNumber(std::uint32_t line, std::uint32_t column, std::size_t begin) {
    if (peek() == '0' && (peek(1) == 'x' || peek(1) == 'X')) {
        advance(); // 0
        advance(); // x
        while (isHexDigit(peek())) advance();
        if (pos_ == begin + 2) {
            return makeInvalid(line, column, begin,
                               "hexadecimal literal must have at least one digit");
        }
    } else {
        while (isDecimalDigit(peek())) advance();
    }
    return makeToken(TokenType::IntegerLiteral, line, column, begin);
}

bool Lexer::consumeEscapeSequence(std::string& error) {
    if (atEnd() || peek() == '\n') {
        error = "unterminated escape sequence";
        return false;
    }
    char c = advance();
    switch (c) {
        case 'n': case 't': case 'r': case '\\':
        case '"': case '\'': case '0':
            return true;
        case 'x': {
            if (!isHexDigit(peek()) || !isHexDigit(peek(1))) {
                error = "\\x escape must be followed by two hexadecimal digits";
                return false;
            }
            advance();
            advance();
            return true;
        }
        default:
            error = "unknown escape sequence '\\" + std::string(1, c) + "'";
            return false;
    }
}

Token Lexer::scanString(std::uint32_t line, std::uint32_t column, std::size_t begin) {
    advance(); // opening quote
    while (true) {
        if (atEnd() || peek() == '\n') {
            // Unterminated: report it and resume scanning at the next line.
            return makeInvalid(line, column, begin, "unterminated string literal");
        }
        char c = peek();
        if (c == '"') {
            advance();
            return makeToken(TokenType::StringLiteral, line, column, begin);
        }
        if (c == '\\') {
            advance();
            std::string error;
            if (!consumeEscapeSequence(error)) {
                return makeInvalid(line, column, begin, error);
            }
        } else {
            advance();
        }
    }
}

Token Lexer::scanCharLiteral(std::uint32_t line, std::uint32_t column, std::size_t begin) {
    advance(); // opening quote
    if (atEnd() || peek() == '\n') {
        return makeInvalid(line, column, begin, "unterminated character literal");
    }
    if (peek() == '\\') {
        advance();
        std::string error;
        if (!consumeEscapeSequence(error)) {
            return makeInvalid(line, column, begin, error);
        }
    } else {
        advance();
    }
    if (peek() != '\'') {
        return makeInvalid(line, column, begin, "character literal must contain exactly one character");
    }
    advance(); // closing quote
    return makeToken(TokenType::CharLiteral, line, column, begin);
}

Token Lexer::scanSlash(std::uint32_t line, std::uint32_t column, std::size_t begin) {
    advance(); // '/'

    if (peek() == '/') {
        // Line comment: everything up to (not including) the newline.
        while (!atEnd() && peek() != '\n') advance();
        return makeToken(TokenType::Comment, line, column, begin);
    }

    if (peek() == '*') {
        advance(); // '*'
        while (true) {
            if (atEnd()) {
                return makeInvalid(line, column, begin, "unterminated block comment");
            }
            if (peek() == '*' && peek(1) == '/') {
                advance(); // '*'
                advance(); // '/'
                return makeToken(TokenType::Comment, line, column, begin);
            }
            advance();
        }
    }

    return makeToken(TokenType::Slash, line, column, begin);
}

} // namespace bminor
