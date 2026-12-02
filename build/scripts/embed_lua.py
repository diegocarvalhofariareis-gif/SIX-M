#!/usr/bin/env python3
"""
Embed Lua file as C++ string literal.
Usage: python3 embed_lua.py <input.lua> >> output.cpp
"""

import sys
import os

def embed_lua(input_path):
    with open(input_path, 'r', encoding='utf-8') as f:
        content = f.read()

    # Escape for C++ string literal
    escaped = content.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n').replace('\r', '\\r').replace('\t', '\\t')

    # Output in chunks to avoid string length limits
    chunk_size = 16000
    print('R"LUA(')
    for i in range(0, len(content), chunk_size):
        print(content[i:i+chunk_size], end='')
    print(')LUA"')

if __name__ == '__main__':
    if len(sys.argv) != 2:
        print(f"Usage: {sys.argv[0]} <input.lua>", file=sys.stderr)
        sys.exit(1)

    embed_lua(sys.argv[1])