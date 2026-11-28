<div align="center">

<img src="logo.png" alt="hexpeek logo" width="110">

<h1>hexpeek</h1>

<p>A fast, dependency-free C++17 hex dumper that highlights byte classes, squeezes repeated lines, searches patterns, and emits C byte arrays.</p>

[![CI](https://github.com/Hinikaa/hexpeek/actions/workflows/ci.yml/badge.svg)](https://github.com/Hinikaa/hexpeek/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-7dcfff.svg)](https://en.cppreference.com/w/cpp/17)
[![Platforms](https://img.shields.io/badge/platforms-Linux%20%7C%20macOS-lightgrey.svg)](#install)

<br>

![hexpeek demo](demo.gif)

</div>

---

## What is hexpeek?

`hexpeek` gives you a clean `hexdump -C` / `xxd` view with visual signal built in: null bytes (`0x00`) render dim gray, other non-printable bytes render yellow, printable ASCII renders at normal contrast, and `--search` matches pop in bold cyan. Color turns on automatically for terminals and turns itself off when piped or when `NO_COLOR` is set.

- **Zero dependencies** — compiles in under a second with any C++17 compiler (`g++` or `clang++`).
- **Slice & width control** — jump with `-s`/`--offset` (decimal or `0x` hex), cap with `-n`/`--length`, and switch row widths (`8`, `16`, or `32`) with `-w`.
- **Duplicate-line squeezing** — collapses repeated rows into `*` just like `hexdump -C`, or shows every row with `-v`.
- **Byte search & C export** — highlight ASCII substrings or `0x...` byte sequences with `--search`, or export valid C arrays with `--c-array`.

---

## Install

Clone and build with `make`, then optionally install into `PREFIX` (defaults to `/usr/local`):

```sh
git clone https://github.com/Hinikaa/hexpeek.git
cd hexpeek
make
sudo make install
```

Custom prefix or compiler:

```sh
make CXX=clang++
make install PREFIX="$HOME/.local"
```

Run the unit and CLI integration test suite:

```sh
make test
```

---

## Quick tour

Inspect the first 64 bytes of a file:

```console
$ hexpeek -n 64 Makefile
00000000  43 58 58 20 20 20 20 20  20 3f 3d 20 67 2b 2b 0a  |CXX      ?= g++.|
00000010  43 58 58 46 4c 41 47 53  20 20 3d 20 2d 73 74 64  |CXXFLAGS  = -std|
00000020  3d 63 2b 2b 31 37 20 2d  4f 32 20 2d 57 61 6c 6c  |=c++17 -O2 -Wall|
00000030  20 2d 57 65 78 74 72 61  20 2d 57 70 65 64 61 6e  | -Wextra -Wpedan|
```

Slice with hex offsets and narrower 8-byte rows:

```console
$ hexpeek -w 8 -s 0x10 -n 16 Makefile
00000010  43 58 58 46 4c 41 47 53  |CXXFLAGS|
00000018  20 20 3d 20 2d 73 74 64  |  = -std|
```

Pipe from `stdin` with automatic duplicate-line squeezing (`*`), or pass `-v` to show every row:

```console
$ python3 -c 'import sys; sys.stdout.buffer.write(b"\x00"*48 + b"ELF\x00OK\n")' | hexpeek
00000000  00 00 00 00 00 00 00 00  00 00 00 00 00 00 00 00  |................|
*
00000030  45 4c 46 00 4f 4b 0a                              |ELF.OK.|
```

Highlight an ASCII or `0x`-prefixed hex byte pattern in bold cyan:

```sh
hexpeek --search 0x7f454c46 binary.elf
hexpeek --search "HTTP/1.1" capture.bin
```

Emit a compilable C byte array:

```console
$ hexpeek -n 16 --c-array Makefile
unsigned char Makefile[] = {
  0x43, 0x58, 0x58, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x3f, 0x3d, 0x20,
  0x67, 0x2b, 0x2b, 0x0a
};
unsigned int Makefile_len = 16;
```

---

## Options & reference

```text
usage: hexpeek [options] [file|-]
```

| Flag | Argument | Description |
| --- | --- | --- |
| `-s`, `--offset`, `--start` | `N` | Start offset in bytes (decimal or `0x` hex) |
| `-n`, `--length` | `N` | Dump at most `N` bytes (decimal or `0x` hex) |
| `-w`, `--width` | `8 \| 16 \| 32` | Bytes per row (default: `16`) |
| `-v` | — | Disable duplicate-line squeezing (`*`) |
| `--c-array` | — | Output as a valid C `unsigned char` array and length |
| `--search` | `PAT` | Highlight ASCII substring or `0x...` hex byte sequence |
| `--color` | — | Force ANSI color output |
| `--no-color` | — | Disable ANSI color output (also honors `NO_COLOR`) |
| `-h`, `--help` | — | Show help and exit |
| `-V`, `--version` | — | Show version and exit |

Reads `stdin` when no file is given or `-` is passed.

### Color legend

| Byte class | Terminal color | ANSI SGR |
| --- | --- | --- |
| Search match (`--search`) | Bold cyan | `\033[1;36m` |
| Null byte (`0x00`) | Dim gray | `\033[90m` |
| Non-printable (`< 0x20` or `>= 0x7f`) | Yellow | `\033[33m` |
| Printable ASCII (`0x20`–`0x7e`) | Default foreground | `\033[0m` |

---

## What hexpeek doesn't do

`hexpeek` is intentionally small and read-only:

- **Not an interactive TUI or hex editor** — it streams formatted output to stdout; it never modifies files in place or patches binaries.
- **No reverse dump (`xxd -r`)** — it dumps bytes and exports C arrays, rather than reconstructing binaries from edited text dumps.
- **No disassembler or protocol decoders** — it inspects raw bytes without ELF/PE/network struct parsing.

---

## How it compares

| Feature | `hexpeek` | `hexdump -C` | `xxd` |
| --- | --- | --- | --- |
| Byte-class ANSI colors | Automatic on TTY | No | No |
| `NO_COLOR` support | Yes | No | No |
| Duplicate-line squeezing (`*`) | Default (`-v` disables) | Default (`-v` disables) | `-a` |
| Row widths (`8`/`16`/`32`) | `-w` | Fixed 16 | `-c` |
| Pattern highlight (`--search`) | ASCII & `0x` hex | No | No |
| C array export (`--c-array`) | Yes | No | `-i` |
| Reverse hex-to-bin | No | No | `-r` |

---

## Under the hood

- [`hexdump.h`](hexdump.h) & [`hexdump.cpp`](hexdump.cpp) — Pure buffer formatting and parsing (`format_row`, `format_dump`, `format_c_array`, `parse_uint64`, `parse_search_pattern`, `find_search_matches`) with zero file or terminal I/O so every formatting path is directly unit-tested.
- [`main.cpp`](main.cpp) — CLI argument handling, file/`stdin` reading, `isatty` + `NO_COLOR` resolution, and exit codes.
- [`test_hexdump.cpp`](test_hexdump.cpp) & [`tests/cli_test.sh`](tests/cli_test.sh) — Unit tests for pure formatting/parsing plus end-to-end CLI tests (including syntax-checking `--c-array` output with `g++`).

---

## License

MIT — see [LICENSE](LICENSE).
