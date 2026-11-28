#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "hexdump.h"

static void test_no_color_full_row() {
	std::vector<unsigned char> bytes = {'H', 'e', 'l', 'l', 'o', ',', ' ', 'w',
	                                     'o', 'r', 'l', 'd', '!', 0x00, 0x01, 0xff};
	std::string row = format_row(0, bytes, false);
	assert(row.find("00000000") == 0);
	assert(row.find("48 65 6c 6c 6f 2c 20 77") != std::string::npos);
	assert(row.find("|Hello, world!...|") != std::string::npos);
}

static void test_partial_row_is_padded() {
	std::vector<unsigned char> bytes = {'a', 'b', 'c'};
	std::string row = format_row(16, bytes, false);
	assert(row.find("00000010") == 0);
	assert(row.find("61 62 63") != std::string::npos);
	assert(row.find("|abc|") != std::string::npos);
}

static void test_non_printable_becomes_dot_in_ascii_column() {
	std::vector<unsigned char> bytes = {0x00, 0x1f, 0x7f, 'A'};
	std::string row = format_row(0, bytes, false);
	assert(row.find("|...A|") != std::string::npos);
}

static void test_color_wraps_hex_and_ascii_without_breaking_length() {
	std::vector<unsigned char> bytes = {0x00, 'A'};
	std::string colored = format_row(0, bytes, true);
	std::string plain = format_row(0, bytes, false);
	assert(colored.size() > plain.size());
	assert(colored.find("\033[") != std::string::npos);
}

static void test_widths_8_16_32() {
	std::vector<unsigned char> bytes8 = {'1', '2', '3', '4', '5', '6', '7', '8'};
	std::string row8 = format_row(0, bytes8, false, 8);
	assert(row8 == "00000000  31 32 33 34 35 36 37 38  |12345678|");

	std::vector<unsigned char> bytes32(32, 'A');
	std::string row32 = format_row(0x20, bytes32, false, 32);
	assert(row32.find("00000020  ") == 0);
	assert(row32.find("|AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA|") != std::string::npos);

	std::vector<unsigned char> partial8 = {'x', 'y'};
	std::string row8p = format_row(8, partial8, false, 8);
	assert(row8p.size() == row8.size() - 6);  // 2 ASCII chars vs 8 -> 6 chars shorter
	assert(row8p.find("|xy|") != std::string::npos);
}

static void test_parse_uint64() {
	uint64_t val = 0;
	assert(parse_uint64("0", val) && val == 0);
	assert(parse_uint64("42", val) && val == 42);
	assert(parse_uint64("0x10", val) && val == 16);
	assert(parse_uint64("0XFF", val) && val == 255);
	assert(!parse_uint64("", val));
	assert(!parse_uint64("0x", val));
	assert(!parse_uint64("-1", val));
	assert(!parse_uint64("12abc", val));
	assert(!parse_uint64("0x1g", val));
	assert(!parse_uint64("999999999999999999999999999", val));
}

static void test_search_pattern_and_matches() {
	std::vector<unsigned char> pat;
	assert(parse_search_pattern("elf", pat));
	assert((pat == std::vector<unsigned char>{'e', 'l', 'f'}));

	assert(parse_search_pattern("0x7f454c46", pat));
	assert((pat == std::vector<unsigned char>{0x7f, 0x45, 0x4c, 0x46}));

	assert(parse_search_pattern("0xde ad be ef", pat));
	assert((pat == std::vector<unsigned char>{0xde, 0xad, 0xbe, 0xef}));

	assert(!parse_search_pattern("", pat));
	assert(!parse_search_pattern("0x", pat));
	assert(!parse_search_pattern("0x123", pat));
	assert(!parse_search_pattern("0xzz", pat));

	std::vector<unsigned char> hay = {'a', 'a', 'a', 'b'};
	std::vector<unsigned char> needle = {'a', 'a'};
	std::vector<bool> mask = find_search_matches(hay, needle);
	assert((mask == std::vector<bool>{true, true, true, false}));
}

static void test_search_highlight_in_dump() {
	std::vector<unsigned char> data(32, 0x00);
	data[14] = 'O';
	data[15] = 'K';
	data[16] = 'O';
	data[17] = 'K';

	DumpOptions opts;
	opts.color = true;
	opts.squeeze = true;
	opts.search_pattern = {'K', 'O'};

	std::string out = format_dump(data, opts);
	assert(out.find("\033[1;36m") != std::string::npos);
	assert(out.find("00000010") != std::string::npos);

	opts.color = false;
	std::string plain = format_dump(data, opts);
	assert(plain.find("\033[") == std::string::npos);
}

static void test_squeeze_and_verbose() {
	std::vector<unsigned char> data(65, 0x00);
	data[64] = 'Z';

	DumpOptions opts;
	opts.squeeze = true;
	std::string squeezed = format_dump(data, opts);
	assert(squeezed.find("\n*\n") != std::string::npos);
	assert(squeezed.find("00000010") == std::string::npos);
	assert(squeezed.find("00000040") != std::string::npos);

	opts.squeeze = false;
	std::string verbose = format_dump(data, opts);
	assert(verbose.find("\n*\n") == std::string::npos);
	assert(verbose.find("00000010") != std::string::npos);
	assert(verbose.find("00000020") != std::string::npos);
	assert(verbose.find("00000030") != std::string::npos);
	assert(verbose.find("00000040") != std::string::npos);
}

static void test_offset_and_length_bounds() {
	std::vector<unsigned char> data = {'0', '1', '2', '3', '4', '5', '6', '7',
	                                   '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'};
	DumpOptions opts;
	opts.offset = 4;
	opts.length = 6;
	std::string out = format_dump(data, opts);
	assert(out.find("00000004") == 0);
	assert(out.find("|456789|") != std::string::npos);

	opts.offset = 100;
	opts.length = UINT64_MAX;
	assert(format_dump(data, opts).empty());
}

static void test_c_array_output() {
	assert(sanitize_c_identifier("dir/my-file.bin") == "my_file_bin");
	assert(sanitize_c_identifier("123.bin") == "_123_bin");

	std::vector<unsigned char> data = {0x48, 0x69, 0x00};
	std::string c_out = format_c_array("greet", data, 12);
	assert(c_out.find("unsigned char greet[] = {") != std::string::npos);
	assert(c_out.find("0x48, 0x69, 0x00") != std::string::npos);
	assert(c_out.find("unsigned int greet_len = 3;") != std::string::npos);

	DumpOptions opts;
	opts.c_array = true;
	opts.c_identifier = "slice";
	opts.offset = 1;
	opts.length = 2;
	std::string dumped = format_dump(data, opts);
	assert(dumped.find("unsigned char slice[] = {\n  0x69, 0x00\n};") != std::string::npos);
	assert(dumped.find("unsigned int slice_len = 2;") != std::string::npos);
}

int main() {
	test_no_color_full_row();
	test_partial_row_is_padded();
	test_non_printable_becomes_dot_in_ascii_column();
	test_color_wraps_hex_and_ascii_without_breaking_length();
	test_widths_8_16_32();
	test_parse_uint64();
	test_search_pattern_and_matches();
	test_search_highlight_in_dump();
	test_squeeze_and_verbose();
	test_offset_and_length_bounds();
	test_c_array_output();
	std::cout << "ok" << std::endl;
	return 0;
}
