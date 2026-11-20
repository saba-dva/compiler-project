#ifndef BMINOR_LOCATION_HPP
#define BMINOR_LOCATION_HPP

#include <cstdint>
#include <ostream>
#include <string>

namespace bminor {

// A position in a source file. Every token and every AST node carries one of
// these so that later stages (diagnostics, IDE navigation) can point back to
// the exact place in the original code.
struct SourceLocation {
    std::string file;   // source file name ("" for synthetic nodes)
    std::uint32_t line = 1;   // 1-based line number
    std::uint32_t column = 1; // 1-based column number (in characters)

    SourceLocation() = default;
    SourceLocation(std::string file_, std::uint32_t line_, std::uint32_t column_)
        : file(std::move(file_)), line(line_), column(column_) {}
};

inline std::ostream& operator<<(std::ostream& os, const SourceLocation& loc) {
    os << loc.file << ':' << loc.line << ':' << loc.column;
    return os;
}

} // namespace bminor

#endif // BMINOR_LOCATION_HPP
