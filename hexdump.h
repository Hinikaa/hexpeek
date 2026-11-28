#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

inline constexpr const char *HEXPEEK_VERSION = "1.0.0";

// Formats one 16-byte row: offset, hex bytes (grouped 8/8), ASCII column.
// Pure string formatting, no I/O -- kept separate from main.cpp so it can
// be tested without files, stdin, or a terminal.
std::string format_row(uint64_t offset, const std::vector<unsigned char> &bytes, bool color);

// Formats a single row with configurable width (8, 16, or 32) and optional
// per-byte highlight flags (e.g., from --search).
std::string format_row(uint64_t offset,
                       const std::vector<unsigned char> &bytes,
                       bool color,
                       size_t width,
                       const std::vector<bool> *highlights = nullptr);

// Parses a non-negative decimal or 0x-prefixed hexadecimal integer.
bool parse_uint64(const std::string &text, uint64_t &out);

// Parses a search query: "0x..." hex bytes or literal ASCII substring.
bool parse_search_pattern(const std::string &query, std::vector<unsigned char> &out);

// Returns a mask of size data.size() marking bytes covered by any match.
std::vector<bool> find_search_matches(const std::vector<unsigned char> &data,
                                      const std::vector<unsigned char> &pattern);

// Converts a file path or label into a valid C identifier.
std::string sanitize_c_identifier(const std::string &name);

// Formats bytes as a C unsigned char array and length variable.
std::string format_c_array(const std::string &identifier,
                           const std::vector<unsigned char> &data,
                           size_t bytes_per_line = 12);

struct DumpOptions {
	uint64_t offset = 0;
	uint64_t length = UINT64_MAX;
	size_t width = 16;
	size_t c_array_width = 12;
	bool color = false;
	bool squeeze = true;
	bool c_array = false;
	std::string c_identifier = "data";
	std::vector<unsigned char> search_pattern;
};

// Formats a full byte buffer according to opts.
std::string format_dump(const std::vector<unsigned char> &data, const DumpOptions &opts);
