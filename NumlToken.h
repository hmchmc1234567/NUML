#ifndef NUML_TOKEN_H
#define NUML_TOKEN_H

#include <cstddef>
#include <string>

enum class NumlTokenType {
	TagOpen,
	TagClose,
	Attribute,
};

struct NumlToken {
	NumlTokenType type;
	size_t row, col;
	std::string name;
	std::string value;
	NumlToken() = default;
	NumlToken(NumlTokenType, size_t, size_t, const std::string&);
	NumlToken(NumlTokenType, size_t, size_t, const std::string&, const std::string&);
};

#endif