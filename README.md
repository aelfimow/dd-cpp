# dd-cpp

A lightweight command-line utility implemented in modern C++20 for block-wise file copying — inspired by the Unix/Linux `dd` tool.

## Current Features

* **Block-wise Binary Copying:** Reads binary data from an input file and writes it block by block to an output file.
* **Configurable Block Size (`bs=`):** Sets the buffer/block size in bytes (default: `512` bytes).
* **Optional Block Count (`count=`):** Limits the number of blocks to copy when specified; copies until end-of-file (`EOF`) when omitted.
* **Binary Size Suffixes (`K`/`k`, `M`/`m`, `G`/`g`):** Supports multipliers of $1024^1$, $1024^2$, and $1024^3$ for both `bs=` and `count=` with overflow checking.
* **Strict Argument Parsing (`std::from_chars`):** Validates positive numeric arguments without locale overhead or partial-string acceptance (e.g., rejecting `123abc`, `0`, or invalid suffixes).
* **Partial Block & EOF Handling:** Reliably detects end-of-file (`EOF`) as well as partial blocks and terminates the copy loop cleanly.
* **Status Output (`dd`-style):** Prints full and partial block counts (`records in` / `records out`), total bytes copied, and the block size used upon completion.
* **Explicit Error Handling:** Immediately reports missing required parameters (`if=`, `of=`), file open failures, and write errors.

## Project Structure

* `main.cpp` – Entry point, argument validation, file stream handling, copy loop, and status output
* `argv_parser.h` / `argv_parser.cpp` – Encapsulation and parsing of command-line arguments (`if=`, `of=`, `bs=`, `count=`) using `std::string_view`, `std::optional`, and `std::from_chars`
* `Makefile` – Incremental build configuration with automatic header dependency tracking (`-MMD -MP`) and `clean` target

## Requirements

* A C++20-compatible compiler (e.g., `g++` 12+ or `clang++`)
* GNU `make` (optional, for building via the provided `Makefile`)

## Building

### Using Make

```bash
make
```

To remove build artifacts (`.o`, `.d`, and the executable):

```bash
make clean
```

### Manual Compilation

```bash
g++ -O3 -std=c++20 -Wall -Wextra -pedantic -Weffc++ main.cpp argv_parser.cpp -o dd-cpp
```

## Usage

```bash
./dd-cpp if=<input_file> of=<output_file> [bs=<size>[K|M|G]] [count=<number>[K|M|G]]
```

### Parameters

| Parameter | Description | Default |
| :--- | :--- | :--- |
| `if=<path>` | Path to the input file | *required* |
| `of=<path>` | Path to the output file | *required* |
| `bs=<size>` | Block size in bytes (positive value $> 0$, optional `K`/`k`, `M`/`m`, `G`/`g` suffix) | `512` |
| `count=<number>` | Number of blocks to copy (positive value $> 0$, optional `K`/`k`, `M`/`m`, `G`/`g` suffix) | *until EOF* |

## Examples

Copy until `EOF` using 64 KiB blocks:

```bash
./dd-cpp if=input.bin of=output.bin bs=64K
```

Copy 10 blocks of 4 MiB each:

```bash
./dd-cpp if=input.bin of=output.bin bs=4M count=10
```

Example output:

```text
10+0 records in
10+0 records out
41943040 bytes copied
Block size: 4194304
```

## Planned Enhancements / Roadmap

* Support `stdin` / `stdout` as default I/O streams when `if=` or `of=` are omitted
* Additional `dd` options such as `skip=` and `seek=`