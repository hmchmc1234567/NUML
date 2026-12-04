#define NOMINMAX
#include "NumlEncodingTools.h"
#include <cstddef>
#include <limits>
#include <Windows.h>

size_t NumlUtf8ToWide(const char* src, wchar_t* dst, size_t cap) {
	if (!src || !dst || !cap || cap > std::numeric_limits<int>::max()) return 0;
	int n = MultiByteToWideChar(CP_UTF8, 0, src, -1, dst, static_cast<int>(cap));
	return static_cast<size_t>(n);
}