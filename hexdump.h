#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Formats one 16-byte row: offset, hex bytes (grouped 8/8), ASCII column.
// Pure string formatting, no I/O -- kept separate from main.cpp so it can
// be tested without files, stdin, or a terminal.
std::string format_row(uint64_t offset, const std::vector<unsigned char> &bytes, bool color);
