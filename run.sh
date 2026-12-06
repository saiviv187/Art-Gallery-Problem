#!/usr/bin/env bash

INPUT_FILE="${1:-input.txt}"
OUTPUT_FILE="${2:-output/output.txt}"
BIN_NAME="app"

if [[ ! -f "$INPUT_FILE" ]]; then
    echo "Input file not found: $INPUT_FILE" >&2
    exit 1
fi

mkdir -p output

g++ -std=c++17 -Wall -O2 \
    main.cpp geometry.cpp dcel.cpp sweep.cpp triangulation.cpp guards.cpp \
    -o "$BIN_NAME"

"./$BIN_NAME" "$OUTPUT_FILE" < "$INPUT_FILE"

python3 vis.py

echo "Text output written to $OUTPUT_FILE"
echo "Plots drawn to output/"
