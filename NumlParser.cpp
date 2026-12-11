#include "NumlParser.h"
#include <cmath>
#include <cstddef>
#include <memory>
#include <string>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <charconv>
#include <system_error>
#include "NumlToken.h"
#include "NumlElement.h"
#include "NumlDocument.h"
#include "NumlRoot.h"
#include "NumlWindow.h"
#include "NumlText.h"
#include "NumlRectangle.h"
#include "NumlTimer.h"
#include "NumlColor.h"

template<class T, class U>
static std::unique_ptr<T> CastUnique(std::unique_ptr<U>& src) {
	if (auto* raw = dynamic_cast<T*>(src.get()))
		return std::unique_ptr<T>(static_cast<T*>(src.release()));
	return nullptr;
}

NumlParserException::NumlParserException(NumlParserExceptionType type, size_t row, size_t col, std::string msg_)
	: type(type), row(row), col(col) {
	msg = ("row " + std::to_string(row) + ", col " + std::to_string(col) + ", parser error: " + std::move(msg_));
}

NumlParser::NumlParser(const std::vector<NumlToken>& src) : src(src) {}
NumlParser::NumlParser(std::vector<NumlToken>&& src) : src(std::move(src)) {}

size_t NumlParserException::GetRow() const {
	return row;
}
size_t NumlParserException::GetCol() const {
	return col;
}
const char* NumlParserException::what() const noexcept {
	return msg.c_str();
}

std::unique_ptr<NumlDocument> NumlParser::Parse() {
	if (src.empty())
		ThrowException(NumlParserExceptionType::InvalidRootElement, 1, 1, "File is empty");
	const NumlToken& r = src[pos];
	if (r.name != "numl")
		ThrowException(NumlParserExceptionType::InvalidRootElement, r.row, r.col, "Root element must be <numl>");
	if (r.type == NumlTokenType::TagClose) {
		std::string errorMsg = "Unexpected closing tag </" + r.name + ">";
		ThrowException(NumlParserExceptionType::MismatchedTag, r.row, r.col, errorMsg);
	}
	Consume();
	auto document = std::make_unique<NumlDocument>();
	auto root = document->GetRoot();
	while (pos < src.size() && src[pos].type != NumlTokenType::TagClose) {
		const NumlToken& t = src[pos];
		auto elem = ParseElement(document.get());
		if (auto window = CastUnique<NumlWindow>(elem))	root->AddChild(std::move(window));
		else if (auto res = CastUnique<NumlResource>(elem)) root->AddResource(std::move(res));
		else ThrowException(
			NumlParserExceptionType::InvalidSecondaryElement,
			t.row, t.col, "Secondary element must be <window> or resource");
	}
	ExpectClose(r);
	if (pos < src.size()) {
		const NumlToken& t = src[pos];
		ThrowException(NumlParserExceptionType::TrailingTokens, t.row, t.col, "File has trailing tokens");
	}
	return document;
}

bool NumlParser::ParseBool(const NumlToken& t) {
	if (t.value == "true" || t.value == "1") return true;
	if (t.value == "false" || t.value == "0") return false;
	std::string errorMsg = "'" + t.value + "' is not a boolean";
	ThrowException(NumlParserExceptionType::InvalidAttributeValue, t.row, t.col, errorMsg);
}
int NumlParser::ParseInt(const NumlToken& t) {
	int res;
	const char* start = t.value.data();
	const char* end = start + t.value.size();
	auto [ptr, ec] = std::from_chars(start, end, res);
	if (ec == std::errc::invalid_argument) {
		std::string errorMsg = "'" + t.value + "' is not a number";
		ThrowException(NumlParserExceptionType::InvalidAttributeValue, t.row, t.col, errorMsg);
	}
	if (ec == std::errc::result_out_of_range) {
		std::string errorMsg = "'" + t.value + "' is out of range";
		ThrowException(NumlParserExceptionType::InvalidAttributeValue, t.row, t.col, errorMsg);
	}
	if (ptr != end) {
		std::string errorMsg = "'" + t.value + "' is not a number";
		ThrowException(NumlParserExceptionType::InvalidAttributeValue, t.row, t.col, errorMsg);
	}
	return res;
}
unsigned int NumlParser::ParseUint(const NumlToken& t) {
	unsigned int res;
	const char* start = t.value.data();
	const char* end = start + t.value.size();
	auto [ptr, ec] = std::from_chars(start, end, res);
	if (ec == std::errc::invalid_argument) {
		std::string errorMsg = "'" + t.value + "' is not a non-negative number";
		ThrowException(NumlParserExceptionType::InvalidAttributeValue, t.row, t.col, errorMsg);
	}
	if (ec == std::errc::result_out_of_range) {
		std::string errorMsg = "'" + t.value + "' is out of range";
		ThrowException(NumlParserExceptionType::InvalidAttributeValue, t.row, t.col, errorMsg);
	}
	if (ptr != end) {
		std::string errorMsg = "'" + t.value + "' is not a non-negative number";
		ThrowException(NumlParserExceptionType::InvalidAttributeValue, t.row, t.col, errorMsg);
	}
	return res;
}
NumlColor NumlParser::ParseColor(const NumlToken& t) {
	if ((t.value.size() != 7 && t.value.size() != 9) || t.value[0] != '#') {
		std::string errorMsg = "'" + t.value + "' is not a color";
		ThrowException(NumlParserExceptionType::InvalidAttributeValue, t.row, t.col, errorMsg);
	}
	unsigned int r, g, b, a = 255;
	auto* rStart = t.value.data() + 1;
	auto* rEnd = rStart + 2;
	auto* gStart = t.value.data() + 3;
	auto* gEnd = gStart + 2;
	auto* bStart = t.value.data() + 5;
	auto* bEnd = bStart + 2;
	auto [rPtr, rEc] = std::from_chars(rStart, rEnd, r, 16);
	auto [gPtr, gEc] = std::from_chars(gStart, gEnd, g, 16);
	auto [bPtr, bEc] = std::from_chars(bStart, bEnd, b, 16);
	if (rEc != std::errc{} || gEc != std::errc{} || bEc != std::errc{}
		|| rPtr != rEnd || gPtr != gEnd || bPtr != bEnd) {
		std::string errorMsg = "'" + t.value + "' is not a color";
		ThrowException(NumlParserExceptionType::InvalidAttributeValue, t.row, t.col, errorMsg);
	}
	if (t.value.size() == 9) {
		auto* aStart = t.value.data() + 7;
		auto* aEnd = aStart + 2;
		auto [aPtr, aEc] = std::from_chars(aStart, aEnd, a, 16);
		if (aEc != std::errc{} || aPtr != aEnd) {
			std::string errorMsg = "'" + t.value + "' is not a color";
			ThrowException(NumlParserExceptionType::InvalidAttributeValue, t.row, t.col, errorMsg);
		}
	}
	return { static_cast<int>(r), static_cast<int>(g), static_cast<int>(b), static_cast<int>(a) };
}

std::unique_ptr<NumlElement> NumlParser::ParseElement(NumlDocument* document) {
	const NumlToken& t = src[pos];
	if (t.name == "window")	return ParseWindow(document);
	else if (t.name == "text") return ParseText(document);
	else if (t.name == "timer") return ParseTimer(document);
	else if (t.name == "rectangle") return ParseRectangle(document);
	else {
		std::string errorMsg = "Unknown tag <" + t.name + ">";
		ThrowException(NumlParserExceptionType::UnknownTag, t.row, t.col, errorMsg);
	}
}
std::unique_ptr<NumlElement> NumlParser::ParseWindow(NumlDocument* document) {
	const NumlToken& t = src[pos];
	Consume();
	std::unordered_map<std::string, NumlToken> attrMap;
	while (pos < src.size() && src[pos].type == NumlTokenType::Attribute) {
		const NumlToken& attr = src[pos];
		if (attrMap.find(attr.name) != attrMap.end()) {
			std::string errorMsg = "Duplicate attribute '" + attr.name + "'";
			ThrowException(NumlParserExceptionType::DuplicateAttribute, attr.row, attr.col, errorMsg);
		}
		attrMap[attr.name] = attr;
		Consume();
	}
	std::unique_ptr<NumlWindow> window;
	if (attrMap.find("id") == attrMap.end()) window = std::make_unique<NumlWindow>();
	else {
		const NumlToken& id = attrMap["id"];
		if (id.value.empty())
			ThrowException(NumlParserExceptionType::InvalidAttributeValue, id.row, id.col, "Id must not be empty");
		window = std::make_unique<NumlWindow>(id.value);
		if (!document->AddElementById(window.get())) {
			std::string errorMsg = "Duplicate id '" + id.value + "'";
			ThrowException(NumlParserExceptionType::DuplicateId, id.row, id.col, errorMsg);
		}
	}
	for (const auto& [name, value] : attrMap) {
		if (name == "id") continue;
		if (name == "left") window->SetLeft(ParseInt(value));
		else if (name == "top") window->SetTop(ParseInt(value));
		else if (name == "width") {
			const unsigned int width = ParseUint(value);
			if (width > static_cast<unsigned int>(INT_MAX))
				ThrowException(
					NumlParserExceptionType::InvalidAttributeValue,
					value.row, value.col, "Attribute 'width' of <window> must be within [0, 2147483647]");
			window->SetWidth(width);
		}
		else if (name == "height") {
			const unsigned int height = ParseUint(value);
			if (height > static_cast<unsigned int>(INT_MAX))
				ThrowException(
					NumlParserExceptionType::InvalidAttributeValue,
					value.row, value.col, "Attribute 'height' of <window> must be within [0, 2147483647]");
			window->SetHeight(height);
		}
		else if (name == "visible") window->SetVisible(ParseBool(value));
		else {
			std::string errorMsg = "Unknown attribute '" + value.name + "' for element <window>";
			ThrowException(NumlParserExceptionType::UnknownAttribute, value.row, value.col, errorMsg);
		}
	}
	while (pos < src.size() && src[pos].type != NumlTokenType::TagClose) {
		auto elem = ParseElement(document);
		if (auto item = CastUnique<NumlItem>(elem)) window->AddChild(std::move(item));
		else if (auto res = CastUnique<NumlResource>(elem)) window->AddResource(std::move(res));
	}
	ExpectClose(t);
	return window;
}
std::unique_ptr<NumlElement> NumlParser::ParseText(NumlDocument* document) {
	const NumlToken& t = src[pos];
	Consume();
	std::unordered_map<std::string, NumlToken> attrMap;
	while (pos < src.size() && src[pos].type == NumlTokenType::Attribute) {
		const NumlToken& attr = src[pos];
		if (attrMap.find(attr.name) != attrMap.end()) {
			std::string errorMsg = "Duplicate attribute '" + attr.name + "'";
			ThrowException(NumlParserExceptionType::DuplicateAttribute, attr.row, attr.col, errorMsg);
		}
		attrMap[attr.name] = attr;
		Consume();
	}
	std::unique_ptr<NumlText> text;
	if (attrMap.find("id") == attrMap.end()) text = std::make_unique<NumlText>();
	else {
		const NumlToken& id = attrMap["id"];
		if (id.value.empty())
			ThrowException(NumlParserExceptionType::InvalidAttributeValue, id.row, id.col, "Id must not be empty");
		text = std::make_unique<NumlText>(id.value);
		if (!document->AddElementById(text.get())) {
			std::string errorMsg = "Duplicate id '" + id.value + "'";
			ThrowException(NumlParserExceptionType::DuplicateId, id.row, id.col, errorMsg);
		}
	}
	for (const auto& [name, value] : attrMap) {
		if (name == "id") continue;
		if (name == "left") text->SetLeft(ParseInt(value));
		else if (name == "top") text->SetTop(ParseInt(value));
		else if (name == "width") {
			const unsigned int width = ParseUint(value);
			if (width > static_cast<unsigned int>(INT_MAX))
				ThrowException(
					NumlParserExceptionType::InvalidAttributeValue,
					value.row, value.col, "Attribute 'width' of <text> must be within [0, 2147483647]");
			text->SetWidth(width);
		}
		else if (name == "height") {
			const unsigned int height = ParseUint(value);
			if (height > static_cast<unsigned int>(INT_MAX))
				ThrowException(
					NumlParserExceptionType::InvalidAttributeValue,
					value.row, value.col, "Attribute 'height' of <text> must be within [0, 2147483647]");
			text->SetHeight(height);
		}
		else if (name == "data") text->SetData(value.value);
		else if (name == "color") text->SetColor(ParseColor(value));
		else {
			std::string errorMsg = "Unknown attribute '" + value.name + "' for element <text>";
			ThrowException(NumlParserExceptionType::UnknownAttribute, value.row, value.col, errorMsg);
		}
	}
	while (pos < src.size() && src[pos].type != NumlTokenType::TagClose) {
		auto elem = ParseElement(document);
		if (auto item = CastUnique<NumlItem>(elem)) text->AddChild(std::move(item));
		else if (auto res = CastUnique<NumlResource>(elem)) text->AddResource(std::move(res));
	}
	ExpectClose(t);
	return text;
}
std::unique_ptr<NumlElement> NumlParser::ParseRectangle(NumlDocument* document) {
	const NumlToken& t = src[pos];
	Consume();
	std::unordered_map<std::string, NumlToken> attrMap;
	while (pos < src.size() && src[pos].type == NumlTokenType::Attribute) {
		const NumlToken& attr = src[pos];
		if (attrMap.find(attr.name) != attrMap.end()) {
			std::string errorMsg = "Duplicate attribute '" + attr.name + "'";
			ThrowException(NumlParserExceptionType::DuplicateAttribute, attr.row, attr.col, errorMsg);
		}
		attrMap[attr.name] = attr;
		Consume();
	}
	std::unique_ptr<NumlRectangle> rectangle;
	if (attrMap.find("id") == attrMap.end()) rectangle = std::make_unique<NumlRectangle>();
	else {
		const NumlToken& id = attrMap["id"];
		if (id.value.empty())
			ThrowException(NumlParserExceptionType::InvalidAttributeValue, id.row, id.col, "Id must not be empty");
		rectangle = std::make_unique<NumlRectangle>(id.value);
		if (!document->AddElementById(rectangle.get())) {
			std::string errorMsg = "Duplicate id '" + id.value + "'";
			ThrowException(NumlParserExceptionType::DuplicateId, id.row, id.col, errorMsg);
		}
	}
	for (const auto& [name, value] : attrMap) {
		if (name == "id") continue;
		if (name == "left") rectangle->SetLeft(ParseInt(value));
		else if (name == "top") rectangle->SetTop(ParseInt(value));
		else if (name == "width") {
			const unsigned int width = ParseUint(value);
			if (width > static_cast<unsigned int>(INT_MAX))
				ThrowException(
					NumlParserExceptionType::InvalidAttributeValue,
					value.row, value.col, "Attribute 'width' of <rectangle> must be within [0, 2147483647]");
			rectangle->SetWidth(width);
		}
		else if (name == "height") {
			const unsigned int height = ParseUint(value);
			if (height > static_cast<unsigned int>(INT_MAX))
				ThrowException(
					NumlParserExceptionType::InvalidAttributeValue,
					value.row, value.col, "Attribute 'height' of <rectangle> must be within [0, 2147483647]");
			rectangle->SetHeight(height);
		}
		else if (name == "color") rectangle->SetColor(ParseColor(value));
		else if (name == "border-width") {
			const unsigned int borderWidth = ParseUint(value);
			if (borderWidth > static_cast<unsigned int>(INT_MAX))
				ThrowException(
					NumlParserExceptionType::InvalidAttributeValue,
					value.row, value.col, "Attribute 'border-width' of <rectangle> must be within [0, 2147483647]");
			rectangle->SetBorderWidth(borderWidth);
		}
		else if (name == "border-color") rectangle->SetBorderColor(ParseColor(value));
		else if (name == "border-radius") {
			const unsigned int borderRadius = ParseUint(value);
			if (borderRadius > static_cast<unsigned int>(INT_MAX))
				ThrowException(
					NumlParserExceptionType::InvalidAttributeValue,
					value.row, value.col, "Attribute 'border-radius' of <rectangle> must be within [0, 2147483647]");
			rectangle->SetBorderRadius(borderRadius);
		}
		else {
			std::string errorMsg = "Unknown attribute '" + value.name + "' for element <rectangle>";
			ThrowException(NumlParserExceptionType::UnknownAttribute, value.row, value.col, errorMsg);
		}
	}
	while (pos < src.size() && src[pos].type != NumlTokenType::TagClose) {
		auto elem = ParseElement(document);
		if (auto item = CastUnique<NumlItem>(elem)) rectangle->AddChild(std::move(item));
		else if (auto res = CastUnique<NumlResource>(elem)) rectangle->AddResource(std::move(res));
	}
	ExpectClose(t);
	return rectangle;
}
std::unique_ptr<NumlElement> NumlParser::ParseTimer(NumlDocument* document) {
	const NumlToken& t = src[pos];
	Consume();
	std::unordered_map<std::string, NumlToken> attrMap;
	while (pos < src.size() && src[pos].type == NumlTokenType::Attribute) {
		const NumlToken& attr = src[pos];
		if (attrMap.find(attr.name) != attrMap.end()) {
			std::string errorMsg = "Duplicate attribute '" + attr.name + "'";
			ThrowException(NumlParserExceptionType::DuplicateAttribute, attr.row, attr.col, errorMsg);
		}
		attrMap[attr.name] = attr;
		Consume();
	}
	std::unique_ptr<NumlTimer> timer;
	if (attrMap.find("id") == attrMap.end()) timer = std::make_unique<NumlTimer>();
	else {
		const NumlToken& id = attrMap["id"];
		if (id.value.empty())
			ThrowException(NumlParserExceptionType::InvalidAttributeValue, id.row, id.col, "Id must not be empty");
		timer = std::make_unique<NumlTimer>(id.value);
		if (!document->AddElementById(timer.get())) {
			std::string errorMsg = "Duplicate id '" + id.value + "'";
			ThrowException(NumlParserExceptionType::DuplicateId, id.row, id.col, errorMsg);
		}
	}
	for (const auto& [name, value] : attrMap) {
		if (name == "id") continue;
		else if (name == "interval") timer->SetInterval(ParseUint(value));
		else {
			std::string errorMsg = "Unknown attribute '" + value.name + "' for element <timer>";
			ThrowException(NumlParserExceptionType::UnknownAttribute, value.row, value.col, errorMsg);
		}
	}
	ExpectClose(t);
	return timer;
}
void NumlParser::Consume() {
	if (pos >= src.size()) return;
	++pos;
}
[[noreturn]] void NumlParser::ThrowException(NumlParserExceptionType type, size_t r, size_t c, const std::string& msg) const {
	throw NumlParserException(type, r, c, msg);
}
void NumlParser::ExpectClose(const NumlToken& open) {
	if (pos >= src.size()) {
		std::string errorMsg = "Element <" + open.name + "> is never closed";
		ThrowException(NumlParserExceptionType::UnclosedElement, open.row, open.col, errorMsg);
	}
	const NumlToken& close = src[pos];
	if (close.type != NumlTokenType::TagClose) {
		std::string errorMsg = "Expected </" + open.name + ">, but got <" + close.name + ">";
		ThrowException(NumlParserExceptionType::MismatchedTag, close.row, close.col, errorMsg);
	}
	if (close.name != open.name) {
		std::string errorMsg = "Expected </" + open.name + ">, but got </" + close.name + ">";
		ThrowException(NumlParserExceptionType::MismatchedTag, close.row, close.col, errorMsg);
	}
	Consume();
}