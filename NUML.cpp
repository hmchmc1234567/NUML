#define NOMINMAX
#define WIN32_LEAN_AND_MEAN

#include <memory>
#include <new>
#include <Windows.h>
#include "NumlFileLoader.h"
#include "NumlDocument.h"
#include "NumlRuntime.h"
#include "NumlEncodingTools.h"

int APIENTRY wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
	std::unique_ptr<NumlDocument> document;
	NumlRuntime rt;
	try {
		document = NumlLoadFile("app.numl");
	}
	catch (const std::bad_alloc&) {
		MessageBoxW(nullptr, L"Out of memory", L"NUML", MB_ICONERROR);
		return -1;
	}
	catch (const std::exception& e) {
		wchar_t buf[256];
		MessageBoxW(
			nullptr, NumlUtf8ToWide(e.what(), buf, 256) ? buf : L"Error message cannot be displayed",
			L"NUML", MB_ICONERROR);
		return -1;
	}
	catch (...) {
		MessageBoxW(nullptr, L"Unknown error", L"NUML", MB_ICONERROR);
		return -1;
	}
	if (!rt.Init()) {
		MessageBoxW(nullptr, L"Runtime initialization failed", L"NUML", MB_ICONERROR);
		return -1;
	}
	if (!rt.Realize(document->GetRoot())) {
		MessageBoxW(nullptr, L"Runtime realize failed", L"NUML", MB_ICONERROR);
		return -1;
	}
	rt.Run();
	return 0;
}