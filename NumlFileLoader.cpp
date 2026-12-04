#include "NumlFileLoader.h"
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include "NumlTokenizer.h"
#include "NumlParser.h"
#include "NumlDocument.h"

NumlFileLoaderException::NumlFileLoaderException(NumlFileLoaderExceptionType type, std::string msg_)
	: type(type) {
	msg = "file loader error: " + std::move(msg_);
}

const char* NumlFileLoaderException::what() const noexcept {
	return msg.c_str();
}

std::unique_ptr<NumlDocument> NumlLoadFile(const std::filesystem::path& path) {
	std::ifstream file(path, std::ios::binary);
	if (!file) {
		std::string errorMsg = "Cannot open '" + path.string() + "'";
		throw NumlFileLoaderException(NumlFileLoaderExceptionType::CannotOpen, errorMsg);
	}
	std::ostringstream ss;
	ss << file.rdbuf();
	if (file.bad()) {
		std::string errorMsg = "Error reading '" + path.string() + "'";
		throw NumlFileLoaderException(NumlFileLoaderExceptionType::ReadError, errorMsg);
	}
	NumlTokenizer tokenizer(std::move(ss).str());
	NumlParser parser(tokenizer.Tokenize());
	return parser.Parse();
}