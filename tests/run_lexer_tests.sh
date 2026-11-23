#!/bin/sh
# Runs the lexer over every test input. Valid inputs must report no errors;
# invalid inputs must report at least one. The lexer must never crash.
set -e

cd "$(dirname "$0")/.."
BIN=build/bminor

if [ ! -x "$BIN" ]; then
    echo "error: $BIN not found; run 'cmake -B build && cmake --build build' first" >&2
    exit 1
fi

fail=0

for f in tests/lexer/valid/*.bminor; do
    echo "== $f (expect 0 errors)"
    if "$BIN" lex "$f" | grep -q "error:"; then
        echo "   FAIL: unexpected lexical error" >&2
        fail=1
    fi
done

for f in tests/lexer/invalid/*.bminor; do
    echo "== $f (expect at least one error)"
    if "$BIN" lex "$f" | grep -q "error:"; then
        echo "   ok: error detected"
    else
        echo "   FAIL: no error detected" >&2
        fail=1
    fi
done

if [ "$fail" -eq 0 ]; then
    echo "all lexer tests passed"
fi
exit $fail
