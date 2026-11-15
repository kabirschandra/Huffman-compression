
#!/usr/bin/env bash
set -euo pipefail

# Resolve project root, regardless of where script is executed
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

SRC_DIR="$ROOT_DIR/src"
TEST_DIR="$ROOT_DIR/tests"
BIN_DIR="$ROOT_DIR/bin"

mkdir -p "$BIN_DIR"

# Compiler configuration
CXX="${CXX:-clang++}"
SANITIZE="${SANITIZE:-0}"

CXXFLAGS=(
    -std=c++17
    -Wall
    -Wextra
    -Werror
    -O2
    -g
    -I"$SRC_DIR"
)

if [[ "$SANITIZE" == "1" ]]; then
    CXXFLAGS+=(
        -O1
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
    )
fi

echo "================================="
echo "       HUFFMAN TEST SUITE"
echo "================================="

echo "[1/2] Compiling tests..."

"$CXX" \
    "${CXXFLAGS[@]}" \
    "$TEST_DIR/test_huffman.c++" \
    -o "$BIN_DIR/test_huffman"

echo "[2/2] Running tests..."
echo

"$BIN_DIR/test_huffman"

echo
echo "All tests completed successfully."
