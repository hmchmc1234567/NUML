#include "NumlTokenizer.h"
#include <cctype>
#include <cstddef>
#include <string>
#include <vector>
#include <utility>

NumlTokenizerException::NumlTokenizerException(NumlTokenizerExceptionType type, size_t row, size_t col, std::string msg_)
	: type(type), row(row), col(col) {
	msg = ("row " + std::to_string(row) + ", col " + std::to_string(col) + ", tokenizer error: " + std::move(msg_));
}

NumlTokenizer::NumlTokenizer(const std::string& src) : src(src) {}
NumlTokenizer::NumlTokenizer(std::string&& src) : src(std::move(src)) {}

size_t NumlTokenizerException::GetRow() const {
	return row;
}
size_t NumlTokenizerException::GetCol() const {
	return col;
}
const char* NumlTokenizerException::what() const noexcept {
	return msg.c_str();
}

std::vector<NumlToken> NumlTokenizer::Tokenize() {
	std::vector<NumlToken> tokens;
	while (pos < src.size()) {
		SkipWhitespace();
		if (pos >= src.size()) break;
		if (src[pos] != '<') {
			std::string errorMsg = std::string("Unexpected character '") + src[pos] + "'";
			ThrowException(NumlTokenizerExceptionType::UnexpectedChar, row, col, errorMsg); 
		}
		const auto tag = ReadTag();
		tokens.insert(tokens.end(), tag.begin(), tag.end());
	}
	return tokens;
}
void NumlTokenizer::Consume() {
	if (pos >= src.size()) return;
	if (src[pos] == '\n') ++row, col = 1;
	else ++col;
	++pos;
}
[[noreturn]] void NumlTokenizer::ThrowException(NumlTokenizerExceptionType type, size_t r, size_t c, const std::string& msg) const {
	throw NumlTokenizerException(type, r, c, msg);
}
void NumlTokenizer::SkipWhitespace() {
	while (pos < src.size()) {
		unsigned char ch = static_cast<unsigned char>(src[pos]);
		if (std::isspace(ch)) Consume();
		else break;
	}
}
std::vector<NumlToken> NumlTokenizer::ReadTag() {
	Consume();
	bool isClose = false;
	if (pos < src.size() && src[pos] == '/') {
		isClose = true;
		Consume();
	}
	SkipWhitespace();
	const size_t start = pos;
	const size_t startRow = row, startCol = col;
	while (pos < src.size() && src[pos] != '>' && !std::isspace(static_cast<unsigned char>(src[pos]))) {
		if (!std::isalnum(static_cast<unsigned char>(src[pos])) && src[pos] != '-') {
			std::string errorMsg = std::string("Unexpected character '") + src[pos] + "'";
			ThrowException(NumlTokenizerExceptionType::UnexpectedChar, row, col, errorMsg);
		}
		Consume();
	}
	if (pos == start)
		ThrowException(NumlTokenizerExceptionType::EmptyTag, row, col, "Empty tag name");
	std::string tagName = src.substr(start, pos - start);
	SkipWhitespace();
	if (pos >= src.size())
		ThrowException(NumlTokenizerExceptionType::UnclosedTag, startRow, startCol, "Unclosed tag");
	if (isClose) {
		if (src[pos] != '>')
			ThrowException(NumlTokenizerExceptionType::UnclosedTag, startRow, startCol, "Unclosed tag");
		Consume();
		return { NumlToken(NumlTokenType::TagClose, startRow, startCol, tagName) };
	}
	std::vector<NumlToken> out;
	out.emplace_back(NumlTokenType::TagOpen, startRow, startCol, tagName);
	SkipWhitespace();
	while (pos < src.size() && src[pos] != '>') {
		out.push_back(ReadAttribute(startRow, startCol));
		SkipWhitespace();
	}
	if (pos >= src.size())
		ThrowException(NumlTokenizerExceptionType::UnclosedTag, startRow, startCol, "Unclosed tag");
	Consume();
	return out;
}
NumlToken NumlTokenizer::ReadAttribute(size_t r, size_t c) {
	if (!(std::isalnum(static_cast<unsigned char>(src[pos])) || src[pos] == '-')) {
		std::string errorMsg = std::string("Unexpected character '") + src[pos] + "'";
		ThrowException(NumlTokenizerExceptionType::UnexpectedChar, row, col, errorMsg);
	}
	const size_t start = pos;
	const size_t startRow = row, startCol = col;
	while (pos < src.size() && (std::isalnum(static_cast<unsigned char>(src[pos])) || src[pos] == '-')) Consume();
	const std::string name = src.substr(start, pos - start);
	SkipWhitespace();
	if (pos >= src.size())
		ThrowException(NumlTokenizerExceptionType::UnclosedTag, r, c, "Unclosed tag");
	if (src[pos] != '=') {
		std::string errorMsg = std::string("Expect '=', but got '") + src[pos] + "'";
		ThrowException(NumlTokenizerExceptionType::UnexpectedChar, row, col, errorMsg);
	}
	Consume();
	SkipWhitespace();
	if (pos >= src.size())
		ThrowException(NumlTokenizerExceptionType::UnclosedTag, r, c, "Unclosed tag");
	if (src[pos] != '"' && src[pos] != '\'') {
		std::string errorMsg = std::string("Expect '\"' or ''', but got '") + src[pos] + "'";
		ThrowException(NumlTokenizerExceptionType::UnexpectedChar, row, col, errorMsg);
	}
	const char quote = src[pos];
	const size_t quoteRow = row, quoteCol = col;
	Consume();
	const size_t valueStart = pos;
	while (pos < src.size() && src[pos] != quote && src[pos] != '\n') Consume();
	if (pos >= src.size() || src[pos] == '\n')
		ThrowException(NumlTokenizerExceptionType::UnclosedString, quoteRow, quoteCol, "Unclosed string");
	const std::string value = src.substr(valueStart, pos - valueStart);
	Consume();
	return NumlToken(NumlTokenType::Attribute, startRow, startCol, name, value);
}