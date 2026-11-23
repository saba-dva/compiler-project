#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "bminor/lexer.hpp"

namespace {

using namespace bminor;

bool readFile(const std::string& path, std::string& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        std::cerr << "error: cannot open '" << path << "'\n";
        return false;
    }
    std::ostringstream buffer;
    buffer << in.rdbuf();
    out = buffer.str();
    return true;
}

// Prints every diagnostic attached to an Invalid token; returns the count.
int reportLexerErrors(const std::vector<Token>& tokens) {
    int errors = 0;
    for (const Token& token : tokens) {
        if (!token.error.empty()) {
            std::cerr << token.location << ": lexical error: " << token.error << "\n";
            ++errors;
        }
    }
    return errors;
}

int runLex(const std::string& path) {
    std::string source;
    if (!readFile(path, source)) return 1;

    Lexer lexer(source, path);
    std::vector<Token> tokens = lexer.tokenizeAll();
    int errors = reportLexerErrors(tokens);
    for (const Token& token : tokens) std::cout << token << "\n";
    return errors == 0 ? 0 : 1;
}

void printUsage(std::ostream& os) {
    os << "usage: bminor <command> <file.bminor>\n"
       << "commands:\n"
       << "  lex       print the token stream\n";
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc != 3) {
        printUsage(std::cerr);
        return 1;
    }

    std::string command = argv[1];
    if (command == "lex") return runLex(argv[2]);

    printUsage(std::cerr);
    return 1;
}
