#!/usr/bin/env bash

set -e
trap 'rm -f tempfile' EXIT

echo "Running tests..."

gcc lexer.c parser.c types.c interpreter.c tests/lexer/*.c tests/parser/*.c tests/interpreter/*.c tests/*.c -std=c23 -w -o tests/temp_compiler -lm
tests/temp_compiler

rm tests/temp_compiler

echo "Tests complete!"
