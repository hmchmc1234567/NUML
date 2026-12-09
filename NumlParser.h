#ifndef NUML_PARSER_H
#define NUML_PARSER_H

#include <cstddef>
#include <exception>
#include <string>
#include <memory>
#include <utility>
#include <vector>
#include <tuple>
#include "NumlToken.h"
#include "NumlElement.h"
#include "NumlDocument.h"

enum class NumlParserExceptionType {
	UnknownTag,
	InvalidRootElement,
	InvalidSecondaryElement,
	TrailingTokens,
	MismatchedTag,
	UnclosedElement,
	UnknownAttribute,
	DuplicateAttribute,
	DuplicateId,
	InvalidAttributeValue
};

class NumlParserException : public std::exception {
public:
	NumlParserException(NumlParserExceptionType, size_t, size_t, std::string);
	size_t GetRow() const;
	size_t GetCol() const;
	const char* what() const noexcept override;
private:
	NumlParserExceptionType type;
	size_t row, col;
	std::string msg;
};

class NumlParser {
public:
	explicit NumlParser(const std::vector<NumlToken>&);
	explicit NumlParser(std::vector<NumlToken>&&);
	std::unique_ptr<NumlDocument> Parse();
private:
	bool ParseBool(const NumlToken&);
	int ParseInt(const NumlToken&);
	unsigned int ParseUint(const NumlToken&);
	std::tuple<int, int, int> ParseColor(const NumlToken&);
	std::unique_ptr<NumlElement> ParseElement(NumlDocument*);
	std::unique_ptr<NumlElement> ParseWindow(NumlDocument*);
	std::unique_ptr<NumlElement> ParseText(NumlDocument*);
	std::unique_ptr<NumlElement> ParseRectangle(NumlDocument*);
	std::unique_ptr<NumlElement> ParseTimer(NumlDocument*);
	void Consume();
	[[noreturn]] void ThrowException(NumlParserExceptionType, size_t, size_t, const std::string&) const;
	void ExpectClose(const NumlToken&);
	const std::vector<NumlToken> src;
	size_t pos = 0;
};

#endif