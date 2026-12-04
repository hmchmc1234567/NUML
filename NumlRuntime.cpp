#define NOMINMAX
#define WIN32_LEAN_AND_MEAN

#include "NumlRuntime.h"
#include <cmath>
#include <algorithm>
#include <string>
#include <vector>
#include <Windows.h>
#include <windowsx.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wrl/client.h>
#include "NumlRoot.h"
#include "NumlWindow.h"
#include "NumlText.h"
#include "NumlEncodingTools.h"

static constexpr wchar_t kWindowClass[] = L"NUML_WINDOW";

struct NumlRuntime::Slot {
	const NumlWindow* window = nullptr;
	NumlRuntime* self = nullptr;
	Microsoft::WRL::ComPtr<ID2D1HwndRenderTarget> rt;
	Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brush;
};

NumlRuntime::~NumlRuntime() {
	Shutdown();
}

bool NumlRuntime::Init() {
	hInst = GetModuleHandleW(nullptr);
	WNDCLASSEXW wc = { sizeof(wc) };
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = ChildProc;
	wc.hInstance = hInst;
	wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	wc.lpszClassName = kWindowClass;
	if (!RegisterClassExW(&wc)) return false;
	if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &factory))) return false;
	if (FAILED(DWriteCreateFactory(
		DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
		reinterpret_cast<IUnknown**>(&dwrite)))) return false;
	HRESULT hr = dwrite->CreateTextFormat(
		L"Segoe UI", nullptr,
		DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
		9.0f * 96.0f / 72.0f, L"", &textFormat);
	if (FAILED(hr)) return false;
	textFormat->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
	return true;
}

bool NumlRuntime::Realize(const NumlRoot* root) {
	if (!root || root->GetChildren().empty()) return false;
	if (!natives.empty()) return false;
	RealizeChildren(root, nullptr);
	return true;
}

void NumlRuntime::OnGeometryChanged(const NumlItem* item) {
	if (auto window = dynamic_cast<const NumlWindow*>(item)) {
		auto it = natives.find(window);
		if (it == natives.end()) return;
		RECT rect = { 0, 0, item->GetWidth(), item->GetHeight() };
		AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
		SetWindowPos(it->second, nullptr,
			item->GetLeft(), item->GetTop(),
			rect.right - rect.left, rect.bottom - rect.top,
			SWP_NOZORDER | SWP_NOACTIVATE);
	}
	else {
		auto it = owners.find(item);
		if (it != owners.end()) InvalidateRect(it->second, nullptr, FALSE);
	}
}
void NumlRuntime::OnVisibleChanged(const NumlItem* item) {
	if (auto window = dynamic_cast<const NumlWindow*>(item)) {
		auto it = natives.find(window);
		if (it == natives.end()) return;
		ShowWindow(it->second, item->GetVisible() ? SW_SHOW : SW_HIDE);
	}
	else {
		auto it = owners.find(item);
		if (it != owners.end()) InvalidateRect(it->second, nullptr, FALSE);
	}
}

void NumlRuntime::Shutdown() {
	shutdownOk = true;
	std::vector<HWND> hWndList;
	hWndList.reserve(natives.size());
	for (auto& kv : natives) hWndList.push_back(kv.second);
	for (HWND hWnd : hWndList) if (IsWindow(hWnd)) DestroyWindow(hWnd);
	natives.clear();
	owners.clear();
	timers.clear();
	hWnds.clear();
	if (factory) {
		factory->Release();
		factory = nullptr;
	}
	if (textFormat) {
		textFormat->Release();
		textFormat = nullptr;
	}
	if (dwrite) {
		dwrite->Release();
		dwrite = nullptr;
	}
}

int NumlRuntime::Run() {
	MSG msg;
	BOOL r;
	while ((r = GetMessageW(&msg, nullptr, 0, 0)) > 0) {
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}
	return (r == 0) ? static_cast<int>(msg.wParam) : -1;
}

NumlRuntime::Slot* NumlRuntime::GetSlot(HWND hWnd) {
	return reinterpret_cast<Slot*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));
}

void NumlRuntime::SetSlot(HWND hWnd, Slot* slot) {
	SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(slot));
}

HWND NumlRuntime::CreateNative(const NumlWindow* window, HWND owner) {
	DWORD style = WS_OVERLAPPEDWINDOW | (window->GetVisible() ? WS_VISIBLE : 0);
	RECT rect = { 0, 0, window->GetWidth(), window->GetHeight() };
	AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
	HWND hWnd = CreateWindowExW(
		0, kWindowClass, L"NUML", style,
		window->GetLeft(), window->GetTop(),
		rect.right - rect.left, rect.bottom - rect.top,
		owner, nullptr, hInst, nullptr);
	if (!hWnd) return nullptr;
	SetSlot(hWnd, new Slot{ window, this });
	natives[window] = hWnd;
	return hWnd;
}

void NumlRuntime::RealizeChildren(const NumlItem* item, HWND owner) {
	for (auto& child : item->GetChildren()) {
		if (auto* window = dynamic_cast<NumlWindow*>(child.get())) {
			HWND hWnd = CreateNative(window, owner);
			if (!hWnd) continue;
			window->rt = this;
			hWnds[hWnd] = window;
			RealizeChildren(window, hWnd);
		}
		else {
			child->rt = this;
			if (owner) owners[child.get()] = owner;
			RealizeChildren(child.get(), owner);
		}
	}
	for (auto& resource : item->GetResources()) {
		if (auto* timer = dynamic_cast<NumlTimer*>(resource.get())) {
			timer->rt = this;
			timers.emplace(timer, TimerReg{ owner, nullptr });
		}
	}
}

LRESULT CALLBACK NumlRuntime::ChildProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	Slot* slot = GetSlot(hWnd);
	switch (msg) {
	case WM_PAINT: {
		PAINTSTRUCT ps;
		BeginPaint(hWnd, &ps);
		if (slot) {
			RECT rect;
			GetClientRect(hWnd, &rect);
			if (!slot->rt) {
				slot->self->factory->CreateHwndRenderTarget(
					D2D1::RenderTargetProperties(),
					D2D1::HwndRenderTargetProperties(hWnd, D2D1::SizeU(rect.right, rect.bottom)),
					slot->rt.GetAddressOf());
				if (slot->rt)
					slot->rt->CreateSolidColorBrush(
						D2D1::ColorF(D2D1::ColorF::Black), slot->brush.GetAddressOf());
			}
			if (slot->rt) {
				slot->rt->BeginDraw();
				slot->rt->Clear(D2D1::ColorF(D2D1::ColorF::White));
				if (slot->brush) {
					for (auto& child : slot->window->GetChildren()) {
						if (auto text = dynamic_cast<NumlText*>(child.get())) {
							if (!child->GetVisible()) continue;
							std::wstring ws(text->GetData().size() + 1, L'\0');
							size_t n = NumlUtf8ToWide(text->GetData().c_str(), ws.data(), ws.size());
							ws.resize(n ? n - 1 : 0);
							slot->rt->DrawTextW(
								ws.c_str(), static_cast<UINT32>(ws.size()),
								slot->self->textFormat, D2D1::RectF(
									static_cast<FLOAT>(text->GetLeft()),
									static_cast<FLOAT>(text->GetTop()),
									static_cast<FLOAT>(text->GetLeft() + text->GetWidth()),
									static_cast<FLOAT>(text->GetTop() + text->GetHeight())),
								slot->brush.Get());
						}
					}
				}
				HRESULT hr = slot->rt->EndDraw();
				if (hr == D2DERR_RECREATE_TARGET) {
					slot->rt.Reset();
					slot->brush.Reset();
				}
			}
		}
		EndPaint(hWnd, &ps);
		return 0;
	}
	case WM_TIMER: {
		auto* timer = reinterpret_cast<const NumlTimer*>(wParam);
		KillTimer(hWnd, wParam);
		if (!slot) return 0;
		auto& self = *slot->self;
		auto it = self.timers.find(timer);
		if (it == self.timers.end()) return 0;
		auto fn = std::move(it->second.fn);
		self.timers.erase(it);
		if (fn) {
			try {
				fn();
			}
			catch (...) {
				OutputDebugStringW(L"Timer callback threw\n");
			}
		}
		InvalidateRect(hWnd, nullptr, FALSE);
		return 0;
	}
	case WM_MOVE:
		if (slot && !IsIconic(hWnd)) {
			auto it = slot->self->hWnds.find(hWnd);
			if (it != slot->self->hWnds.end()) {
				auto* window = it->second;
				window->rect.point.left = GET_X_LPARAM(lParam);
				window->rect.point.top = GET_Y_LPARAM(lParam);
			}
		}
		break;
	case WM_SIZE:
		if (slot && slot->rt) slot->rt->Resize(D2D1::SizeU(LOWORD(lParam), HIWORD(lParam)));
		if (slot && wParam != SIZE_MINIMIZED) {
			auto it = slot->self->hWnds.find(hWnd);
			if (it != slot->self->hWnds.end()) {
				auto* window = it->second;
				window->rect.size.width = LOWORD(lParam);
				window->rect.size.height = HIWORD(lParam);
			}
		}
		return 0;
	case WM_ERASEBKGND:
		return 1;
	case WM_KEYDOWN:
		if (wParam == VK_ESCAPE) DestroyWindow(hWnd);
		return 0;
	case WM_NCDESTROY:
		if (slot) {
			slot->self->natives.erase(slot->window);
			slot->self->hWnds.erase(hWnd);
			for (auto it = slot->self->owners.begin(); it != slot->self->owners.end(); ) {
				if (it->second == hWnd) it = slot->self->owners.erase(it);
				else ++it;
			}
			if (slot->self->natives.empty() && !slot->self->shutdownOk) PostQuitMessage(0);
			SetWindowLongPtrW(hWnd, GWLP_USERDATA, 0);
			delete slot;
		}
		return 0;
	}
	return DefWindowProcW(hWnd, msg, wParam, lParam);
}

bool NumlRuntime::StartTimer(const NumlTimer* timer, std::function<void()> fn) {
	auto it = timers.find(timer);
	if (it == timers.end()) return false;
	UINT interval = timer->interval;
	if (!SetTimer(
		it->second.hWnd, reinterpret_cast<UINT_PTR>(timer),
		interval, nullptr)) return false;
	it->second.fn = std::move(fn);
	return true;
}