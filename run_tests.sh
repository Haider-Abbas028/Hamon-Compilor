#!/usr/bin/env bash
# Hamon test runner: good files must pass, bad files must report errors.
set -u
cd "$(dirname "$0")"

make >/dev/null || exit 1
failed=0

echo "=== Positive tests ==="
for f in tests/hello.hm tests/loops.hm tests/switch.hm tests/functions.hm \
         tests/arrays.hm tests/all_features.hm tests/opt_demo.hm; do
    printf '  %-28s ' "$f"
    if ./hamon "$f" >/dev/null 2>&1; then
        echo OK
    else
        echo FAIL
        failed=$((failed + 1))
    fi
done

echo "=== Negative tests (errors expected) ==="
for f in tests/bad_syntax.hm tests/sem_errors.hm; do
    printf '  %-28s ' "$f"
    if ./hamon "$f" >/dev/null 2>&1; then
        echo FAIL
        failed=$((failed + 1))
    else
        echo OK
    fi
done

printf '  %-28s ' "tests/tokens.hm (lexer)"
if ./hamon-lexer tests/tokens.hm >/dev/null 2>&1; then
    echo FAIL
    failed=$((failed + 1))
else
    echo OK
fi

echo "=== Pipeline demo ==="
printf '  %-28s ' "--asm (cost report)"
if ./hamon tests/opt_demo.hm --asm 2>/dev/null | grep -q "Total cost:"; then
    echo OK
else
    echo FAIL
    failed=$((failed + 1))
fi

printf '  %-28s ' "--run (execution)"
if printf '42\n' | ./hamon tests/all_features.hm --run >/dev/null 2>&1; then
    echo OK
else
    echo FAIL
    failed=$((failed + 1))
fi

if [ "$failed" -eq 0 ]; then
    echo "All tests passed."
else
    echo "$failed test(s) failed."
fi
exit "$failed"
