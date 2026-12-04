#include "NumlToken.h"
#include <cstddef>
#include <string>

NumlToken::NumlToken(NumlTokenType type, size_t row, size_t col, const std::string& name)
	: type(type), row(row), col(col), name(name) {}
NumlToken::NumlToken(NumlTokenType type, size_t row, size_t col, const std::string& name, const std::string& value)
	: type(type), row(row), col(col), name(name), value(value) {}