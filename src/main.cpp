#include <iostream>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "usage: bminor <command> <file.bminor>\n"
                  << "commands:\n"
                  << "  lex       print the token stream\n"
                  << "  parse     print the abstract syntax tree\n"
                  << "  highlight highlight the file (ANSI / HTML)\n";
        return 1;
    }

    std::cerr << "error: command '" << argv[1] << "' is not implemented yet\n";
    return 1;
}
