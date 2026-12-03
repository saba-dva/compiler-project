# bminor

A compiler front-end for the **B-Minor** programming language with IDE-style
code analysis features.

The system follows the classic compiler front-end pipeline:

```
source code ──► lexer ──► parser ──► AST ──► (semantic analysis)
                                 │
                                 └──► syntax highlighter ──► ANSI / HTML output
```

Components:

- **Lexer** — converts the raw character stream into a stream of typed tokens
  (keywords, identifiers, literals, operators, comments, ...), tracking the
  exact source location of every token.
- **Parser** — a recursive-descent parser driven by the documented B-Minor
  grammar, producing an abstract syntax tree (AST) and recovering from syntax
  errors using panic-mode recovery.
- **Syntax highlighter** — AST-aware highlighting of B-Minor source code,
  rendered either as ANSI escape codes for the terminal or as a standalone
  HTML/CSS page.

## Building

Requires CMake ≥ 3.16 and a C++17 compiler.

```sh
cmake -B build
cmake --build build
```

## Usage

```sh
build/bminor lex file.bminor                    # token stream
build/bminor parse file.bminor                  # abstract syntax tree
build/bminor highlight --ansi file.bminor       # ANSI-highlighted source
build/bminor highlight --html file.bminor out.html
```

## Tests

```sh
tests/run_lexer_tests.sh
tests/run_parser_tests.sh
```

## License

Course project — all rights reserved by the author.
