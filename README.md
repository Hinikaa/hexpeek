# hexpeek

Minimal colored hex dumper.

## Overview

`xxd`/`hexdump -C` with one addition: null bytes render dim gray and other
non-printable bytes render yellow, so long runs of padding or binary noise
are visually distinct from the interesting parts of a dump at a glance.
Color is automatic when stdout is a terminal and off automatically when
piped -- no `--no-color` needed for scripting, though the flag exists.

## Install

```
make
```

## Usage

```
./hexpeek [file|-] [--start N] [--length N] [--color|--no-color]
```

Reads stdin if no file is given or `-` is passed.

## Example

```
$ ./hexpeek somefile.bin
00000000  48 65 6c 6c 6f 2c 20 77  6f 72 6c 64 21 00 01 ff  |Hello, world!...|
00000010  0a 73 65 63 6f 6e 64 20  6c 69 6e 65 20 68 65 72  |.second line her|
```

## Notes

- The formatting logic (`hexdump.cpp`) is separated from file/stdin/TTY
  handling (`main.cpp`) specifically so it can be unit tested with
  synthetic byte buffers -- `make test`.

## License

MIT, see `LICENSE`.
