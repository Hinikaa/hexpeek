// Minimal colored hex dumper. Null bytes dim, non-printable/non-null
// bytes yellow, printable bytes and the ASCII column plain -- color is
// disabled automatically when output isn't a terminal or NO_COLOR is set.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <unistd.h>
#include <vector>

#include "hexdump.h"

namespace {

enum class ColorMode { Auto, Always, Never };

std::vector<unsigned char> read_all(std::istream &in) {
	return std::vector<unsigned char>(std::istreambuf_iterator<char>(in),
	                                  std::istreambuf_iterator<char>());
}

void print_help() {
	std::cout
	    << "usage: hexpeek [options] [file|-]\n\n"
	    << "Minimal colored hex dumper. Reads stdin if no file is given or '-' is passed.\n\n"
	    << "options:\n"
	    << "  -s, --offset N      start offset in bytes (decimal or 0x hex; alias: --start)\n"
	    << "  -n, --length N      dump at most N bytes (decimal or 0x hex)\n"
	    << "  -w, --width N       bytes per row: 8, 16, or 32 (default: 16)\n"
	    << "  -v                  disable duplicate-line squeezing ('*')\n"
	    << "      --c-array       output as a valid C unsigned char array\n"
	    << "      --search PAT    highlight ASCII string or 0x... hex byte sequence\n"
	    << "      --color         force ANSI color output\n"
	    << "      --no-color      disable ANSI color output (also honors NO_COLOR)\n"
	    << "  -h, --help          show this help and exit\n"
	    << "  -V, --version       show version and exit\n";
}

bool take_value(int argc, char **argv, int &i, const std::string &flag, std::string &val) {
	size_t eq = flag.find('=');
	if (eq != std::string::npos) {
		val = flag.substr(eq + 1);
		return true;
	}
	if (i + 1 < argc) {
		val = argv[++i];
		return true;
	}
	std::cerr << "error: missing argument for '" << flag << "'\n";
	return false;
}

}  // namespace

int main(int argc, char **argv) {
	std::string path;
	bool have_path = false;
	bool width_explicit = false;
	ColorMode color_mode = ColorMode::Auto;
	DumpOptions opts;

	for (int i = 1; i < argc; i++) {
		std::string arg = argv[i];
		std::string key = arg;
		size_t eq = arg.find('=');
		if (eq != std::string::npos && arg.rfind("--", 0) == 0) {
			key = arg.substr(0, eq);
		}

		if (key == "-s" || key == "--offset" || key == "--start") {
			std::string val;
			if (!take_value(argc, argv, i, arg, val)) return 1;
			if (!parse_uint64(val, opts.offset)) {
				std::cerr << "error: invalid offset '" << val << "'\n";
				return 1;
			}
		} else if (key == "-n" || key == "--length") {
			std::string val;
			if (!take_value(argc, argv, i, arg, val)) return 1;
			if (!parse_uint64(val, opts.length)) {
				std::cerr << "error: invalid length '" << val << "'\n";
				return 1;
			}
		} else if (key == "-w" || key == "--width") {
			std::string val;
			if (!take_value(argc, argv, i, arg, val)) return 1;
			uint64_t w = 0;
			if (!parse_uint64(val, w) || (w != 8 && w != 16 && w != 32)) {
				std::cerr << "error: width must be 8, 16, or 32\n";
				return 1;
			}
			opts.width = static_cast<size_t>(w);
			width_explicit = true;
		} else if (arg == "-v") {
			opts.squeeze = false;
		} else if (arg == "--c-array") {
			opts.c_array = true;
		} else if (key == "--search") {
			std::string val;
			if (!take_value(argc, argv, i, arg, val)) return 1;
			if (!parse_search_pattern(val, opts.search_pattern)) {
				std::cerr << "error: invalid search pattern '" << val << "'\n";
				return 1;
			}
		} else if (arg == "--color") {
			color_mode = ColorMode::Always;
		} else if (arg == "--no-color") {
			color_mode = ColorMode::Never;
		} else if (arg == "-h" || arg == "--help") {
			print_help();
			return 0;
		} else if (arg == "-V" || arg == "--version") {
			std::cout << "hexpeek " << HEXPEEK_VERSION << "\n";
			return 0;
		} else if (arg != "-" && arg.rfind("-", 0) == 0) {
			std::cerr << "error: unknown option '" << arg << "'\n";
			return 1;
		} else {
			if (have_path) {
				std::cerr << "error: unexpected extra argument '" << arg << "'\n";
				return 1;
			}
			path = arg;
			have_path = true;
		}
	}

	if (width_explicit) {
		opts.c_array_width = opts.width;
	}

	std::vector<unsigned char> data;
	if (path.empty() || path == "-") {
		data = read_all(std::cin);
		opts.c_identifier = "stdin_data";
	} else {
		std::ifstream f(path, std::ios::binary);
		if (!f) {
			std::cerr << "error: cannot open '" << path << "'\n";
			return 1;
		}
		data = read_all(f);
		opts.c_identifier = sanitize_c_identifier(path);
	}

	const char *no_color_env = std::getenv("NO_COLOR");
	bool env_no_color = (no_color_env != nullptr && no_color_env[0] != '\0');
	if (color_mode == ColorMode::Always) {
		opts.color = true;
	} else if (color_mode == ColorMode::Never) {
		opts.color = false;
	} else {
		opts.color = !env_no_color && (isatty(fileno(stdout)) != 0);
	}

	std::cout << format_dump(data, opts);
	return 0;
}
