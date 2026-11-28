#!/usr/bin/env bash
set -euo pipefail

BIN="./hexpeek"
TMPDIR="$(mktemp -d)"
trap 'rm -rf "$TMPDIR"' EXIT

# Create deterministic binary fixture: 48 zero bytes + "HELLO\n" + 0xde 0xad 0xbe 0xef
python3 -c '
data = b"\x00" * 48 + b"HELLO_WORLD!" + b"\xde\xad\xbe\xef"
open("'"$TMPDIR"'/sample.bin", "wb").write(data)
'

# 1. --help and --version
"$BIN" --help | grep -q -- "--offset"
"$BIN" --version | grep -q "hexpeek "

# 2. Stdin default and explicit '-'
out_stdin="$(printf 'ABCD' | "$BIN")"
out_dash="$(printf 'ABCD' | "$BIN" -)"
[ "$out_stdin" = "$out_dash" ]
echo "$out_stdin" | grep -q "41 42 43 44"
echo "$out_stdin" | grep -q "|ABCD|"

# 3. Duplicate-line squeezing '*' vs -v
out_sq="$("$BIN" "$TMPDIR/sample.bin")"
echo "$out_sq" | grep -qx '\*'
! echo "$out_sq" | grep -q "^00000010"

out_v="$("$BIN" -v "$TMPDIR/sample.bin")"
! echo "$out_v" | grep -qx '\*'
echo "$out_v" | grep -q "^00000010"
echo "$out_v" | grep -q "^00000020"

# 4. -s / --offset (decimal & 0x hex) and -n / --length
out_off="$("$BIN" -s 0x30 -n 12 "$TMPDIR/sample.bin")"
echo "$out_off" | grep -q "^00000030  48 45 4c 4c 4f 5f 57 4f  52 4c 44 21"
[ "$(echo "$out_off" | wc -l)" -eq 1 ]

out_start="$("$BIN" --start 48 --length 0x05 "$TMPDIR/sample.bin")"
echo "$out_start" | grep -q "|HELLO|"

# 5. -w widths 8, 16, 32
out_w8="$("$BIN" -w 8 -s 0x30 -n 8 "$TMPDIR/sample.bin")"
echo "$out_w8" | grep -qx "00000030  48 45 4c 4c 4f 5f 57 4f  |HELLO_WO|"

out_w32="$("$BIN" -w 32 -s 0x20 -n 32 "$TMPDIR/sample.bin")"
echo "$out_w32" | grep -q "^00000020  00 00"
echo "$out_w32" | grep -q "|................HELLO_WORLD!....|"

# 6. --c-array produces valid compilable C code
"$BIN" -s 0x30 -n 16 --c-array "$TMPDIR/sample.bin" > "$TMPDIR/arr.c"
grep -q "unsigned char sample_bin\[\] = {" "$TMPDIR/arr.c"
grep -q "unsigned int sample_bin_len = 16;" "$TMPDIR/arr.c"
g++ -x c++ -std=c++17 -Wall -Wextra -Wpedantic -fsyntax-only "$TMPDIR/arr.c"

# 7. --search (ASCII and 0x hex) + --color / --no-color / NO_COLOR
out_search_ascii="$("$BIN" --color --search WORLD -s 0x30 "$TMPDIR/sample.bin")"
printf '%s' "$out_search_ascii" | grep -q $'\033\[1;36m'

out_search_hex="$("$BIN" --color --search 0xdeadbeef -s 0x30 "$TMPDIR/sample.bin")"
printf '%s' "$out_search_hex" | grep -q $'\033\[1;36m'

out_nocolor="$("$BIN" --color --no-color --search WORLD -s 0x30 "$TMPDIR/sample.bin")"
! printf '%s' "$out_nocolor" | grep -q $'\033\['

out_env_nocolor="$(NO_COLOR=1 "$BIN" --search WORLD -s 0x30 "$TMPDIR/sample.bin")"
! printf '%s' "$out_env_nocolor" | grep -q $'\033\['

# 8. Error cases return non-zero
! "$BIN" -w 12 "$TMPDIR/sample.bin" 2>/dev/null
! "$BIN" -s -5 "$TMPDIR/sample.bin" 2>/dev/null
! "$BIN" --search 0x123 "$TMPDIR/sample.bin" 2>/dev/null
! "$BIN" --unknown-flag 2>/dev/null
! "$BIN" "$TMPDIR/does_not_exist.bin" 2>/dev/null

echo "cli_test ok"
