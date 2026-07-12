// Minimal colored hex dumper. Null bytes dim, non-printable/non-null
// bytes yellow, printable bytes and the ASCII column plain -- color is
// disabled automatically when output isn't a terminal.
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <unistd.h>
#include <vector>

#include "hexdump.h"

static std::vector<unsigned char> read_all(std::istream &in) {
	return std::vector<unsigned char>(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

int main(int argc, char **argv) {
	std::string path;
	uint64_t start = 0;
	uint64_t length = UINT64_MAX;
	bool force_color = false;
	bool force_no_color = false;

	for (int i = 1; i < argc; i++) {
		std::string arg = argv[i];
		if (arg == "--start" && i + 1 < argc) {
			start = std::stoull(argv[++i]);
		} else if (arg == "--length" && i + 1 < argc) {
			length = std::stoull(argv[++i]);
		} else if (arg == "--color") {
			force_color = true;
		} else if (arg == "--no-color") {
			force_no_color = true;
		} else if (arg == "-h" || arg == "--help") {
			std::cerr << "usage: hexpeek [file|-] [--start N] [--length N] [--color|--no-color]\n";
			return 0;
		} else {
			path = arg;
		}
	}

	std::vector<unsigned char> data;
	if (path.empty() || path == "-") {
		data = read_all(std::cin);
	} else {
		std::ifstream f(path, std::ios::binary);
		if (!f) {
			std::cerr << "error: cannot open '" << path << "'\n";
			return 1;
		}
		data = read_all(f);
	}

	bool color = force_color || (!force_no_color && isatty(fileno(stdout)));

	uint64_t end = (length == UINT64_MAX) ? data.size() : std::min<uint64_t>(data.size(), start + length);
	for (uint64_t offset = start; offset < end; offset += 16) {
		size_t row_len = std::min<uint64_t>(16, end - offset);
		std::vector<unsigned char> row(data.begin() + offset, data.begin() + offset + row_len);
		std::cout << format_row(offset, row, color) << "\n";
	}

	return 0;
}
