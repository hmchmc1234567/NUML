#define NOMINMAX
#define WIN32_LEAN_AND_MEAN

#include <memory>
#include <new>
#include <Windows.h>
#include "NumlFileLoader.h"
#include "NumlDocument.h"
#include "NumlText.h"
#include "NumlTimer.h"
#include "NumlRuntime.h"
#include "NumlEncodingTools.h"

int APIENTRY wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
	NumlRuntime rt;
	std::unique_ptr<NumlDocument> document;
	try {
		document = NumlLoadFile("app.numl");
	}
	catch (const std::bad_alloc&) {
		MessageBoxW(nullptr, L"Out of memory", L"NUML", MB_ICONERROR);
		return -1;
	}
	catch (const std::exception& e) {
		wchar_t buf[256];
		MessageBoxW(nullptr, NumlUtf8ToWide(e.what(), buf, 256) ? buf : L"Error message cannot be displayed", L"NUML", MB_ICONERROR);
		return -1;
	}
	if (!rt.Init()) return -1;
	if (!rt.Realize(document->GetRoot())) return -1;
	auto* text = document->GetElementById<NumlText>("text");
	auto* timer = document->GetElementById<NumlTimer>("timer");
	if (text && timer) timer->Start([text] {text->SetVisible(false);});
	rt.Run();
	return 0;
}