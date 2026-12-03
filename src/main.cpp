#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "bminor/highlighter.hpp"
#include "bminor/lexer.hpp"
#include "bminor/parser.hpp"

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

int runParse(const std::string& path) {
    std::string source;
    if (!readFile(path, source)) return 1;

    Lexer lexer(source, path);
    std::vector<Token> tokens = lexer.tokenizeAll();
    int errors = reportLexerErrors(tokens);

    Parser parser(tokens, path);
    auto program = parser.parseProgram();
    for (const Diagnostic& d : parser.diagnostics()) {
        std::cerr << d.location << ": syntax error: " << d.message << "\n";
    }

    printAST(*program, std::cout);
    return (errors == 0 && parser.diagnostics().empty()) ? 0 : 1;
}

// Runs the pipeline up to the AST and highlights the original source.
int runHighlight(const std::string& path, const std::string& format,
                 const std::string& outputPath) {
    std::string source;
    if (!readFile(path, source)) return 1;

    Lexer lexer(source, path);
    std::vector<Token> tokens = lexer.tokenizeAll();
    int errors = reportLexerErrors(tokens);

    Parser parser(tokens, path);
    auto program = parser.parseProgram();
    for (const Diagnostic& d : parser.diagnostics()) {
        std::cerr << d.location << ": syntax error: " << d.message << "\n";
    }

    Highlighter highlighter(tokens, program.get());

    if (format == "--html") {
        std::string html = highlighter.toHTML(source);
        std::ofstream file;
        if (!outputPath.empty()) {
            file.open(outputPath, std::ios::binary);
            if (!file) {
                std::cerr << "error: cannot write '" << outputPath << "'\n";
                return 1;
            }
            file << html;
        } else {
            std::cout << html;
        }
    } else {
        std::cout << highlighter.toANSI(source);
    }

    return (errors == 0 && parser.diagnostics().empty()) ? 0 : 1;
}

void printUsage(std::ostream& os) {
    os << "usage: bminor <command> ...\n"
       << "commands:\n"
       << "  bminor lex <file.bminor>                 print the token stream\n"
       << "  bminor parse <file.bminor>               print the abstract syntax tree\n"
       << "  bminor highlight --ansi <file.bminor>    print ANSI-highlighted source\n"
       << "  bminor highlight --html <file.bminor> [out.html]\n";
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 3) {
        printUsage(std::cerr);
        return 1;
    }

    std::string command = argv[1];
    if (command == "lex" && argc == 3) return runLex(argv[2]);
    if (command == "parse" && argc == 3) return runParse(argv[2]);
    if (command == "highlight" && argc >= 4) {
        std::string format = argv[2];
        if (format != "--ansi" && format != "--html") {
            printUsage(std::cerr);
            return 1;
        }
        return runHighlight(argv[3], format, argc >= 5 ? argv[4] : "");
    }

    printUsage(std::cerr);
    return 1;
}
