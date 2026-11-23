#!/bin/sh
# Runs the parser over every test input. Valid inputs must parse with no
# diagnostics; invalid inputs must produce diagnostics AND still yield a
# recovered AST (panic mode must not give up).
set -e

cd "$(dirname "$0")/.."
BIN=build/bminor

if [ ! -x "$BIN" ]; then
    echo "error: $BIN not found; run 'cmake -B build && cmake --build build' first" >&2
    exit 1
fi

fail=0

for f in tests/parser/valid/*.bminor; do
    echo "== $f (expect clean parse)"
    if ! "$BIN" parse "$f" >/dev/null 2>"tests/.stderr"; then
        echo "   FAIL: parser reported errors:" >&2
        cat "tests/.stderr" >&2
        fail=1
    fi
done

for f in tests/parser/invalid/*.bminor; do
    echo "== $f (expect errors, but a recovered AST)"
    "$BIN" parse "$f" >"tests/.stdout" 2>"tests/.stderr" || true
    if [ ! -s "tests/.stderr" ]; then
        echo "   FAIL: no diagnostic was produced" >&2
        fail=1
    fi
    if [ ! -s "tests/.stdout" ]; then
        echo "   FAIL: no AST was printed (parser did not recover)" >&2
        fail=1
    fi
done

rm -f "tests/.stdout" "tests/.stderr"

if [ "$fail" -eq 0 ]; then
    echo "all parser tests passed"
fi
exit $fail
