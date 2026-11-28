#include "hexdump.h"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>

namespace {

// Dim gray for null, yellow for other non-printable, default for printable.
const char *color_for(unsigned char byte) {
	if (byte == 0) return "\033[90m";
	if (byte < 0x20 || byte >= 0x7f) return "\033[33m";
	return "\033[0m";
}

const char *color_for_index(unsigned char byte,
                            size_t index,
                            const std::vector<bool> *highlights) {
	if (highlights != nullptr && index < highlights->size() && (*highlights)[index]) {
		return "\033[1;36m";
	}
	return color_for(byte);
}

int hex_digit_value(unsigned char ch) {
	if (ch >= '0' && ch <= '9') return ch - '0';
	if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
	if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
	return -1;
}

}  // namespace

std::string format_row(uint64_t offset, const std::vector<unsigned char> &bytes, bool color) {
	return format_row(offset, bytes, color, 16, nullptr);
}

std::string format_row(uint64_t offset,
                       const std::vector<unsigned char> &bytes,
                       bool color,
                       size_t width,
                       const std::vector<bool> *highlights) {
	char offset_buf[32];
	std::snprintf(offset_buf, sizeof(offset_buf), "%08llx", static_cast<unsigned long long>(offset));

	std::string line = offset_buf;
	line += "  ";

	for (size_t i = 0; i < width; i++) {
		if (i < bytes.size()) {
			char hex[32];
			if (color) {
				std::snprintf(hex,
				              sizeof(hex),
				              "%s%02x\033[0m",
				              color_for_index(bytes[i], i, highlights),
				              bytes[i]);
			} else {
				std::snprintf(hex, sizeof(hex), "%02x", bytes[i]);
			}
			line += hex;
			line += " ";
		} else {
			line += "   ";
		}
		if ((i + 1) % 8 == 0 && i + 1 < width) {
			line += " ";
		}
	}

	line += " |";
	for (size_t i = 0; i < bytes.size(); i++) {
		unsigned char byte = bytes[i];
		if (color) {
			line += color_for_index(byte, i, highlights);
		}
		line += std::isprint(byte) ? static_cast<char>(byte) : '.';
		if (color) {
			line += "\033[0m";
		}
	}
	line += "|";

	return line;
}

bool parse_uint64(const std::string &text, uint64_t &out) {
	if (text.empty()) {
		return false;
	}

	int base = 10;
	size_t start = 0;
	if (text.size() >= 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
		base = 16;
		start = 2;
		if (start >= text.size()) {
			return false;
		}
	}

	for (size_t i = start; i < text.size(); i++) {
		unsigned char ch = static_cast<unsigned char>(text[i]);
		if (base == 16 ? !std::isxdigit(ch) : !std::isdigit(ch)) {
			return false;
		}
	}

	errno = 0;
	char *endptr = nullptr;
	unsigned long long val = std::strtoull(text.c_str() + start, &endptr, base);
	if (errno == ERANGE || endptr != text.c_str() + text.size()) {
		return false;
	}

	out = static_cast<uint64_t>(val);
	return true;
}

bool parse_search_pattern(const std::string &query, std::vector<unsigned char> &out) {
	out.clear();
	if (query.empty()) {
		return false;
	}

	if (query.size() >= 2 && query[0] == '0' && (query[1] == 'x' || query[1] == 'X')) {
		std::string hex;
		hex.reserve(query.size() - 2);
		for (size_t i = 2; i < query.size(); i++) {
			unsigned char ch = static_cast<unsigned char>(query[i]);
			if (std::isspace(ch)) {
				continue;
			}
			if (!std::isxdigit(ch)) {
				return false;
			}
			hex.push_back(static_cast<char>(ch));
		}
		if (hex.empty() || (hex.size() % 2) != 0) {
			return false;
		}
		out.reserve(hex.size() / 2);
		for (size_t i = 0; i < hex.size(); i += 2) {
			int hi = hex_digit_value(static_cast<unsigned char>(hex[i]));
			int lo = hex_digit_value(static_cast<unsigned char>(hex[i + 1]));
			out.push_back(static_cast<unsigned char>((hi << 4) | lo));
		}
		return true;
	}

	out.assign(query.begin(), query.end());
	return true;
}

std::vector<bool> find_search_matches(const std::vector<unsigned char> &data,
                                      const std::vector<unsigned char> &pattern) {
	std::vector<bool> mask(data.size(), false);
	if (pattern.empty() || pattern.size() > data.size()) {
		return mask;
	}

	for (size_t i = 0; i + pattern.size() <= data.size(); i++) {
		if (std::equal(pattern.begin(), pattern.end(), data.begin() + i)) {
			for (size_t j = 0; j < pattern.size(); j++) {
				mask[i + j] = true;
			}
		}
	}
	return mask;
}

std::string sanitize_c_identifier(const std::string &name) {
	size_t slash = name.find_last_of("/\\");
	std::string base = (slash == std::string::npos) ? name : name.substr(slash + 1);
	if (base.empty()) {
		return "data";
	}

	std::string id;
	id.reserve(base.size() + 1);
	for (unsigned char ch : base) {
		if (std::isalnum(ch) || ch == '_') {
			id.push_back(static_cast<char>(ch));
		} else {
			id.push_back('_');
		}
	}

	if (std::isdigit(static_cast<unsigned char>(id[0]))) {
		id.insert(id.begin(), '_');
	}
	return id;
}

std::string format_c_array(const std::string &identifier,
                           const std::vector<unsigned char> &data,
                           size_t bytes_per_line) {
	std::string id = identifier.empty() ? "data" : identifier;
	if (bytes_per_line == 0) {
		bytes_per_line = 12;
	}

	std::string out = "unsigned char " + id + "[] = {\n";
	for (size_t i = 0; i < data.size(); i++) {
		if (i % bytes_per_line == 0) {
			out += "  ";
		} else {
			out += " ";
		}
		char buf[8];
		std::snprintf(buf, sizeof(buf), "0x%02x", data[i]);
		out += buf;
		if (i + 1 < data.size()) {
			out += ",";
		}
		if ((i + 1) % bytes_per_line == 0 || i + 1 == data.size()) {
			out += "\n";
		}
	}
	out += "};\n";
	out += "unsigned int " + id + "_len = " + std::to_string(data.size()) + ";\n";
	return out;
}

std::string format_dump(const std::vector<unsigned char> &data, const DumpOptions &opts) {
	uint64_t available = (opts.offset < data.size()) ? (data.size() - opts.offset) : 0;
	uint64_t count = std::min<uint64_t>(available, opts.length);
	uint64_t end = opts.offset + count;

	if (opts.c_array) {
		std::vector<unsigned char> slice;
		if (count > 0) {
			slice.assign(data.begin() + opts.offset, data.begin() + end);
		}
		return format_c_array(opts.c_identifier, slice, opts.c_array_width);
	}

	if (count == 0) {
		return "";
	}

	size_t width = (opts.width == 8 || opts.width == 16 || opts.width == 32) ? opts.width : 16;

	std::vector<bool> matches;
	if (!opts.search_pattern.empty()) {
		std::vector<unsigned char> slice(data.begin() + opts.offset, data.begin() + end);
		matches = find_search_matches(slice, opts.search_pattern);
	}

	std::string out;
	bool has_prev = false;
	bool in_squeeze = false;
	std::vector<unsigned char> prev_row;
	std::vector<bool> prev_hl;

	for (uint64_t pos = opts.offset; pos < end; pos += width) {
		size_t row_len = static_cast<size_t>(std::min<uint64_t>(width, end - pos));
		std::vector<unsigned char> row(data.begin() + pos, data.begin() + pos + row_len);

		std::vector<bool> row_hl;
		const std::vector<bool> *hl_ptr = nullptr;
		if (!matches.empty()) {
			size_t rel = static_cast<size_t>(pos - opts.offset);
			row_hl.assign(matches.begin() + rel, matches.begin() + rel + row_len);
			hl_ptr = &row_hl;
		}

		if (opts.squeeze && has_prev && row == prev_row && row_hl == prev_hl) {
			if (!in_squeeze) {
				out += "*\n";
				in_squeeze = true;
			}
			continue;
		}

		in_squeeze = false;
		out += format_row(pos, row, opts.color, width, hl_ptr);
		out += '\n';
		prev_row = std::move(row);
		prev_hl = std::move(row_hl);
		has_prev = true;
	}

	return out;
}
