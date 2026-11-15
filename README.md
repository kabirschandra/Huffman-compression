# Huffman compression — test suite

A dependency-free C++17 test suite for your existing `Huffman` class. It tests frequency counting, tree construction, code generation, encoding, and decoding **without modifying your implementation**.

## Installation

Copy the **entire `huffman-test-suite/` folder** into the root of your project, alongside `src/`:

```text
Huffman-compression/
├── src/
│   ├── huffman.h++
│   └── main.c++
└── huffman-test-suite/
    ├── README.md
    ├── run_tests.sh
    └── tests/
        └── test_huffman.c++
```

If your header has a different filename or location, adjust `HEADER` and the `#include` in the test source.

## Running tests (Linux / macOS / WSL)

From the project root:

```bash
./huffman-test-suite/run_tests.sh
```

Or from inside the test-suite folder:

```bash
./run_tests.sh
```

If the test-suite folder is stored elsewhere, pass the project root:

```bash
./run_tests.sh /absolute/path/to/Huffman-compression
```

The script compiles with Clang, C++17, `-Wall -Wextra -Werror`, and then runs the tests. If Clang is unavailable but GCC is installed:

```bash
CXX=g++ ./huffman-test-suite/run_tests.sh
```

For AddressSanitizer and UndefinedBehaviorSanitizer (supported compilers):

```bash
SANITIZE=1 ./huffman-test-suite/run_tests.sh
```

## What is tested?

| Test | Purpose |
| --- | --- |
| Frequency counting | Checks unique symbols, frequencies, and first-seen order |
| Known Huffman distribution | Verifies code lengths and 224-bit weighted cost for `{5,9,12,13,16,45}` |
| Prefix-free codes | Ensures no generated code prefixes another |
| Single symbol | Checks one-symbol tree and repeated-byte decoding |
| Two symbols | Checks the smallest nontrivial Huffman tree |
| Text round-trip | Encodes and decodes readable text |
| Binary round-trip | Includes `0x00`, `0xFF`, and other non-text bytes |
| All 256 byte values | Exercises the full `uint8_t` alphabet |
| Skewed frequencies | Tests highly uneven symbol distributions |
| Repeated tree construction | Checks independent successive calls |
| Randomized round-trips | Runs 150 reproducible pseudo-random cases |

Each round-trip test generates frequencies, builds a tree, creates a code table, encodes, decodes, and checks byte-for-byte equality.

## Example output

```text
[PASS] frequency counting
[PASS] known Huffman distribution
...
[PASS] 150 randomized round-trips

11/11 tests passed
```

This is an **illustration of successful output**, not a claim that the suite has passed against your project.

## Notes and limitations

- The current Huffman API rejects empty input with `assert`, so empty-input tests are deliberately omitted.
- Tests assume the public static methods and header filename match the implementation you shared.
- The decoder currently takes `std::vector<bool>&`, so the tests pass a mutable copy of the encoded bits.
- The current tree builder uses `SIZE_MAX` as a consumed-node sentinel; these tests do not deliberately create `size_t` overflow or sentinel collisions.
- Malformed compressed streams are not tested because the current decoder uses assertions, which abort the process.
- The tests validate in-memory bit sequences, **not** file serialization, bit padding, or reconstruction of the tree from a file.
- If your compiler reports warnings as errors, fix the reported implementation issue rather than disabling `-Werror`.

The script returns exit code `0` when all tests pass and a nonzero code on compilation failure or a failing test.
