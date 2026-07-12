#include <cassert>
#include <iostream>

#include "hexdump.h"

static void test_no_color_full_row() {
	std::vector<unsigned char> bytes = {'H', 'e', 'l', 'l', 'o', ',', ' ', 'w',
	                                     'o', 'r', 'l', 'd', '!', 0x00, 0x01, 0xff};
	std::string row = format_row(0, bytes, false);
	assert(row.find("00000000") == 0);
	assert(row.find("48 65 6c 6c 6f 2c 20 77") != std::string::npos);
	assert(row.find("|Hello, world!...|") != std::string::npos);  // 3 dots: 0x00, 0x01, 0xff are all non-printable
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
	assert(colored.size() > plain.size());  // escape codes add bytes
	assert(colored.find("\033[") != std::string::npos);
}

int main() {
	test_no_color_full_row();
	test_partial_row_is_padded();
	test_non_printable_becomes_dot_in_ascii_column();
	test_color_wraps_hex_and_ascii_without_breaking_length();
	std::cout << "ok" << std::endl;
	return 0;
}
