# dd-cpp

A lightweight command-line utility implemented in modern C++20 for block-wise file copying — inspired by the Unix/Linux `dd` tool.

## Current Features

* **Block-wise Binary Copying:** Reads binary data from an input file and writes it block by block to an output file.

* **Configurable Block Size (`bs=`):** Sets the buffer/block size in bytes (default: `512` bytes).

* **Optional Block Count (`count=`):** Limits the number of blocks to copy when specified; copies until end-of-file (`EOF`) when omitted.

* **Input & Output Block Offsets (`skip=`, `seek=`):** Skips `skip` blocks from the input stream before reading (using `seekg` with a sequential read fallback for non-seekable streams) and advances `seek` blocks into the output file before writing (preserving existing data when seeking).

* **Batch Job File (`args=`):** Reads a configuration file line by line and executes each non-empty line as a separate copy job. When `args=` is specified, other command-line arguments are ignored.

* **Binary Size Suffixes (`K`/`k`, `M`/`m`, `G`/`g`):** Supports multipliers of $1024^1$, $1024^2$, and $1024^3$ for `bs=`, `count=`, `skip=`, and `seek=` with overflow checking.

* **Strict Argument Parsing (`std::from_chars`):** Validates positive numeric arguments without locale overhead or partial-string acceptance (e.g., rejecting `123abc`, `0`, or invalid suffixes).

* **Partial Block & EOF Handling:** Reliably detects end-of-file (`EOF`) as well as partial blocks and terminates the copy loop cleanly.

* **Status Output (`dd`-style):** Prints full and partial block counts (`records in` / `records out`), total bytes copied, and the block size used upon completion.

* **Explicit Error Handling:** Immediately reports missing required parameters (`if=`, `of=`), file open failures, offset overflows, batch file errors (including line numbers), and write errors.

## Project Structure

* `main.cpp` – Entry point, batch runner for `args=`, argument validation, input/output skipping and seeking, copy loop, and status output

* `argv_parser.h` / `argv_parser.cpp` – Encapsulation and parsing of command-line arguments and token lists (`if=`, `of=`, `args=`, `bs=`, `count=`, `skip=`, `seek=`) using `std::string_view`, `std::optional`, and `std::from_chars`

* `Makefile` – Incremental build configuration with automatic header dependency tracking (`-MMD -MP`) and `clean` target

## Requirements

* A C++20-compatible compiler (e.g., `g++` 12+ or `clang++`)

* GNU `make` (optional, for building via the provided `Makefile`)

## Building

### Using Make

```
make


```

To remove build artifacts (`.o`, `.d`, and the executable):

```
make clean


```

### Manual Compilation

```
g++ -O3 -std=c++20 -Wall -Wextra -pedantic -Weffc++ main.cpp argv_parser.cpp -o dd-cpp


```

## Usage

Single job:

```
./dd-cpp if=<input_file> of=<output_file> [bs=<size>[K|M|G]] [count=<number>[K|M|G]] [skip=<blocks>[K|M|G]] [seek=<blocks>[K|M|G]]


```

Batch mode (ignores other CLI arguments):

```
./dd-cpp args=<jobs_file>


```

### Parameters

| Parameter | Description | Default |
| ----- | ----- | ----- |
| `if=<path>` | Path to the input file | *required* (in single-job mode) |
| `of=<path>` | Path to the output file | *required* (in single-job mode) |
| `args=<path>` | Path to a text file containing one job per non-empty line; ignores other CLI arguments | *none* |
| `bs=<size>` | Block size in bytes (positive value $> 0$, optional `K`/`k`, `M`/`m`, `G`/`g` suffix) | `512` |
| `count=<number>` | Number of blocks to copy (positive value $> 0$, optional `K`/`k`, `M`/`m`, `G`/`g` suffix) | *until EOF* |
| `skip=<blocks>` | Number of `bs`-sized blocks to skip at the start of the input file (optional `K`/`k`, `M`/`m`, `G`/`g` suffix) | `0` |
| `seek=<blocks>` | Number of `bs`-sized blocks to skip at the start of the output file before writing (optional `K`/`k`, `M`/`m`, `G`/`g` suffix) | `0` |

## Examples

Copy until `EOF` using 64 KiB blocks:

```
./dd-cpp if=input.bin of=output.bin bs=64K


```

Copy 10 blocks of 4 MiB each:

```
./dd-cpp if=input.bin of=output.bin bs=4M count=10


```

Skip the first 2 MiB (`skip=2` with `bs=1M`) of the input file and write at an offset of 4 MiB (`seek=4`) into the output file:

```
./dd-cpp if=input.bin of=output.bin bs=1M skip=2 seek=4 count=8


```

Run multiple jobs from a batch file (`jobs.txt`, one job per line):

```
./dd-cpp args=jobs.txt


```

Example output:

```
10+0 records in
10+0 records out
41943040 bytes copied
Block size: 4194304


```

## Planned Enhancements / Roadmap

* Support `stdin` / `stdout` as default I/O streams when `if=` or `of=` are omitted

* Support `ibs=` and `obs=` for separate input and output block sizes

* Support `status=none` / `status=progress` output modes