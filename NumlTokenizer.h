#ifndef NUML_TOKENIZER_H
#define NUML_TOKENIZER_H

#include <cstddef>
#include <exception>
#include <string>
#include <utility>
#include <vector>
#include "NumlToken.h"

enum class NumlTokenizerExceptionType {
	UnexpectedChar,
	UnclosedTag,
	UnclosedString,
	EmptyTag,
};

class NumlTokenizerException : public std::exception {
public:
	NumlTokenizerException(NumlTokenizerExceptionType, size_t, size_t, std::string);
	size_t GetRow() const;
	size_t GetCol() const;
	const char* what() const noexcept override;
private:
	NumlTokenizerExceptionType type;
	size_t row, col;
	std::string msg;
};

class NumlTokenizer {
public:
	explicit NumlTokenizer(const std::string&);
	explicit NumlTokenizer(std::string&&);
	std::vector<NumlToken> Tokenize();
private:
	void Consume();
	[[noreturn]] void ThrowException(NumlTokenizerExceptionType, size_t, size_t, const std::string&) const;
	void SkipWhitespace();
	std::vector<NumlToken> ReadTag();
	NumlToken ReadAttribute(size_t, size_t);
	std::string src;
	size_t pos = 0;
	size_t row = 1, col = 1;
};

#endif