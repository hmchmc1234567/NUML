#ifndef NUML_FILE_LOADER_H
#define NUML_FILE_LOADER_H

#include <exception>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>
#include "NumlDocument.h"

enum class NumlFileLoaderExceptionType {
	CannotOpen,
	ReadError
};

class NumlFileLoaderException : public std::exception {
public:
	NumlFileLoaderException(NumlFileLoaderExceptionType, std::string);
	const char* what() const noexcept override;
private:
	NumlFileLoaderExceptionType type;
	std::string msg;
};

std::unique_ptr<NumlDocument> NumlLoadFile(const std::filesystem::path&);

#endif