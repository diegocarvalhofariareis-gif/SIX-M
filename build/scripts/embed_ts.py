#!/usr/bin/env python3
"""
Embed TypeScript/JavaScript file as C++ string literal.
Usage: python3 embed_ts.py <input.ts> >> output.cpp
"""

import sys
import os

def embed_ts(input_path):
    with open(input_path, 'r', encoding='utf-8') as f:
        content = f.read()

    # Escape for C++ raw string literal
    # Check if content contains )TS" sequence
    delimiter = "TS"
    counter = 0
    while f"){delimiter}\"" in content:
        counter += 1
        delimiter = f"TS{counter}"

    print(f'R"{delimiter}(')
    print(content, end='')
    print(f'){delimiter}"')

if __name__ == '__main__':
    if len(sys.argv) != 2:
        print(f"Usage: {sys.argv[0]} <input.ts>", file=sys.stderr)
        sys.exit(1)

    embed_ts(sys.argv[1])