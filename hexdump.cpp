#include "hexdump.h"

#include <cctype>
#include <cstdio>

namespace {

// dim gray for null, yellow for other non-printable, default for printable
const char *color_for(unsigned char byte) {
	if (byte == 0) return "\033[90m";
	if (byte < 0x20 || byte >= 0x7f) return "\033[33m";
	return "\033[0m";
}

}  // namespace

std::string format_row(uint64_t offset, const std::vector<unsigned char> &bytes, bool color) {
	char offset_buf[32];
	std::snprintf(offset_buf, sizeof(offset_buf), "%08llx", static_cast<unsigned long long>(offset));

	std::string line = offset_buf;
	line += "  ";

	for (size_t i = 0; i < 16; i++) {
		if (i < bytes.size()) {
			char hex[32];
			if (color) {
				std::snprintf(hex, sizeof(hex), "%s%02x\033[0m", color_for(bytes[i]), bytes[i]);
			} else {
				std::snprintf(hex, sizeof(hex), "%02x", bytes[i]);
			}
			line += hex;
			line += " ";
		} else {
			line += "   ";
		}
		if (i == 7) {
			line += " ";
		}
	}

	line += " |";
	for (unsigned char byte : bytes) {
		if (color) {
			line += color_for(byte);
		}
		line += std::isprint(byte) ? static_cast<char>(byte) : '.';
		if (color) {
			line += "\033[0m";
		}
	}
	line += "|";

	return line;
}
