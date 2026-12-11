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
#include "NumlRectangle.h"
#include "NumlEncodingTools.h"

static constexpr wchar_t kWindowClass[] = L"NUML_WINDOW";
static constexpr wchar_t kMsgHostClass[] = L"NUML_MSG_HOST";
static constexpr auto kWindowStyle = WS_OVERLAPPEDWINDOW;

static void RenderChildren(
	ID2D1HwndRenderTarget* target, ID2D1SolidColorBrush* brush,
	const NumlItem* item, FLOAT left, FLOAT top, IDWriteTextFormat* format) {
	for (auto& child : item->GetChildren()) {
		if (dynamic_cast<NumlWindow*>(child.get())) continue;
		if (!child->GetVisible()) continue;
		const int width = child->GetWidth();
		const int height = child->GetHeight();
		const FLOAT offsetLeft = left + child->GetLeft();
		const FLOAT offsetTop = top + child->GetTop();
		const FLOAT offsetRight = offsetLeft + width;
		const FLOAT offsetBottom = offsetTop + height;
		const auto rect = D2D1::RectF(offsetLeft, offsetTop, offsetRight, offsetBottom);
		if (auto* text = dynamic_cast<const NumlText*>(child.get())) {
			const auto& [r, g, b, a] = text->GetColor();
			brush->SetColor(D2D1::ColorF(r / 255.f, g / 255.f, b / 255.f, a / 255.f));
			std::wstring ws(text->GetData().size() + 1, L'\0');
			size_t n = NumlUtf8ToWide(text->GetData().c_str(), ws.data(), ws.size());
			ws.resize(n ? n - 1 : 0);
			target->DrawTextW(ws.c_str(), static_cast<UINT32>(ws.size()), format, rect, brush);
		}
		if (auto* rectangle = dynamic_cast<const NumlRectangle*>(child.get())) {
			const auto& [r, g, b, a] = rectangle->GetColor();
			brush->SetColor(D2D1::ColorF(r / 255.f, g / 255.f, b / 255.f, a / 255.f));
			const int borderRadius = rectangle->GetBorderRadius();
			const FLOAT effectRadius = std::min({
				static_cast<FLOAT>(borderRadius), width / 2.f, height / 2.f });
			const int borderWidth = rectangle->GetBorderWidth();
			const FLOAT effectBorderWidth = std::min({
				static_cast<FLOAT>(borderWidth), width / 2.f, height / 2.f });
			if (effectBorderWidth * 2LL < width && effectBorderWidth * 2LL < height) {
				const auto innerRect = D2D1::RectF(
					offsetLeft + effectBorderWidth, offsetTop + effectBorderWidth,
					offsetRight - effectBorderWidth, offsetBottom - effectBorderWidth);
				const FLOAT innerRadius = std::max(0.f, effectRadius - effectBorderWidth);
				if (innerRadius) {
					const auto innerRoundedRect = D2D1::RoundedRect(innerRect, innerRadius, innerRadius);
					target->FillRoundedRectangle(innerRoundedRect, brush);
				}
				else target->FillRectangle(innerRect, brush);
			}
			if (effectBorderWidth) {
				const auto& [br, bg, bb, ba] = rectangle->GetBorderColor();
				brush->SetColor(D2D1::ColorF(br / 255.f, bg / 255.f, bb / 255.f, ba / 255.f));
				const FLOAT half = effectBorderWidth / 2.f;
				const auto borderRect = D2D1::RectF(
					offsetLeft + half, offsetTop + half, offsetRight - half, offsetBottom - half);
				if (effectRadius) {
					const FLOAT pathRadius = std::max(0.f, effectRadius - half);
					const auto borderRoundedRect = D2D1::RoundedRect(borderRect, pathRadius, pathRadius);
					target->DrawRoundedRectangle(borderRoundedRect, brush, effectBorderWidth);
				}
				else target->DrawRectangle(borderRect, brush, effectBorderWidth);
			}
		}
		RenderChildren(target, brush, child.get(), offsetLeft, offsetTop, format);
	}
}

struct NumlRuntime::Slot {
	const NumlWindow* window = nullptr;
	NumlRuntime* self = nullptr;
	Microsoft::WRL::ComPtr<ID2D1HwndRenderTarget> target;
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
	WNDCLASSEXW mhc = { sizeof(mhc) };
	mhc.lpfnWndProc = MsgHostProc;
	mhc.hInstance = hInst;
	mhc.lpszClassName = kMsgHostClass;
	if (!RegisterClassExW(&wc) || !RegisterClassExW(&mhc)) {
		Shutdown();
		return false;
	}
	if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &factory))) {
		Shutdown();
		return false;
	}
	if (FAILED(DWriteCreateFactory(
		DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
		reinterpret_cast<IUnknown**>(&dwrite)))) {
		Shutdown();
		return false;
	}
	if (FAILED(dwrite->CreateTextFormat(
		L"Segoe UI", nullptr,
		DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
		9.0f * 96.0f / 72.0f, L"", &textFormat))) {
		Shutdown();
		return false;
	}
	textFormat->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
	return true;
}

bool NumlRuntime::Realize(const NumlRoot* root) {
	if (!root || root->GetChildren().empty()) return false;
	if (!natives.empty()) return false;
	if (!RealizeChildren(root, nullptr)) {
		Shutdown();
		return false;
	}
	return true;
}

void NumlRuntime::OnGeneralChanged(const NumlItem* item) {
	auto it = owners.find(item);
	if (it != owners.end()) InvalidateRect(it->second, nullptr, FALSE);
}
void NumlRuntime::OnGeometryChanged(const NumlItem* item) {
	if (auto window = dynamic_cast<const NumlWindow*>(item)) {
		auto it = natives.find(window);
		if (it == natives.end()) return;
		RECT rect = { 0, 0, item->GetWidth(), item->GetHeight() };
		AdjustWindowRect(&rect, kWindowStyle, FALSE);
		SetWindowPos(it->second, nullptr,
			item->GetLeft(), item->GetTop(),
			rect.right - rect.left, rect.bottom - rect.top,
			SWP_NOZORDER | SWP_NOACTIVATE);
	}
	else OnGeneralChanged(item);
}
void NumlRuntime::OnVisibleChanged(const NumlItem* item) {
	if (auto window = dynamic_cast<const NumlWindow*>(item)) {
		auto it = natives.find(window);
		if (it == natives.end()) return;
		ShowWindow(it->second, item->GetVisible() ? SW_SHOW : SW_HIDE);
	}
	else OnGeneralChanged(item);
}

void NumlRuntime::Shutdown() {
	shutdownOk = true;
	std::vector<HWND> hWndList;
	hWndList.reserve(natives.size());
	for (auto& [k, v] : natives) hWndList.push_back(v);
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
	if (globalMsgHost) {
		DestroyWindow(globalMsgHost);
		globalMsgHost = nullptr;
	}
	shutdownOk = false;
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
	DWORD style = kWindowStyle | (window->GetVisible() ? WS_VISIBLE : 0);
	RECT rect = { 0, 0, window->GetWidth(), window->GetHeight() };
	AdjustWindowRect(&rect, kWindowStyle, FALSE);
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

bool NumlRuntime::RealizeChildren(const NumlItem* item, HWND owner) {
	for (auto& child : item->GetChildren()) {
		if (auto* window = dynamic_cast<NumlWindow*>(child.get())) {
			HWND hWnd = CreateNative(window, owner);
			if (!hWnd) return false;
			window->rt = this;
			hWnds[hWnd] = window;
			if (!RealizeChildren(window, hWnd)) return false;
		}
		else {
			if (!owner) return false;
			child->rt = this;
			if (owner) owners[child.get()] = owner;
			if (!RealizeChildren(child.get(), owner)) return false;
		}
	}
	for (auto& resource : item->GetResources()) {
		if (auto* timer = dynamic_cast<NumlTimer*>(resource.get())) {
			if (!owner) {
				if (!globalMsgHost) {
					globalMsgHost = CreateWindowExW(
						0, kMsgHostClass, L"", 0,
						0, 0, 0, 0,
						HWND_MESSAGE, nullptr, hInst, nullptr);
					if (!globalMsgHost) return false;
					SetWindowLongPtrW(globalMsgHost, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
				}
			}
			timer->rt = this;
			timers[timer] = TimerReg{ owner ? owner : globalMsgHost, 0, nullptr };
		}
	}
	return true;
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
			if (!slot->target) {
				slot->self->factory->CreateHwndRenderTarget(
					D2D1::RenderTargetProperties(),
					D2D1::HwndRenderTargetProperties(hWnd, D2D1::SizeU(rect.right, rect.bottom)),
					slot->target.GetAddressOf());
				if (slot->target)
					slot->target->CreateSolidColorBrush(
						D2D1::ColorF(D2D1::ColorF::Black), slot->brush.GetAddressOf());
			}
			if (slot->target) {
				slot->target->BeginDraw();
				slot->target->Clear(D2D1::ColorF(D2D1::ColorF::White));
				if (slot->brush)
					RenderChildren(
						slot->target.Get(), slot->brush.Get(),
						slot->window, 0.f, 0.f, slot->self->textFormat);
				HRESULT hr = slot->target->EndDraw();
				if (hr == D2DERR_RECREATE_TARGET) {
					slot->target.Reset();
					slot->brush.Reset();
				}
			}
		}
		EndPaint(hWnd, &ps);
		return 0;
	}
	case WM_TIMER: {
		auto* timer = reinterpret_cast<const NumlTimer*>(wParam);
		if (!slot) return 0;
		auto* self = slot->self;
		auto it = self->timers.find(timer);
		if (it == self->timers.end()) return 0;
		if (it->second.remainder > 0 && !(--it->second.remainder)) {
			KillTimer(hWnd, wParam);
			const auto fn = std::move(it->second.fn);
			it->second.fn = nullptr;
			if (fn) {
				try {
					fn();
				}
				catch (...) {
					OutputDebugStringW(L"Timer callback threw");
				}
			}
		}
		else {
			const auto fn = it->second.fn;
			if (fn) {
				try {
					fn();
				}
				catch (...) {
					OutputDebugStringW(L"Timer callback threw");
				}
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
		if (slot && slot->target) slot->target->Resize(D2D1::SizeU(LOWORD(lParam), HIWORD(lParam)));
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
			for (auto it = slot->self->timers.begin(); it != slot->self->timers.end(); ) {
				if (it->second.hWnd == hWnd) it = slot->self->timers.erase(it);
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
LRESULT CALLBACK NumlRuntime::MsgHostProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_TIMER: {
		auto* timer = reinterpret_cast<const NumlTimer*>(wParam);
		auto* self = reinterpret_cast<NumlRuntime*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));
		if (!self) return 0;
		auto it = self->timers.find(timer);
		if (it == self->timers.end()) return 0;
		if (it->second.remainder > 0 && !(--it->second.remainder)) {
			KillTimer(hWnd, wParam);
			const auto fn = std::move(it->second.fn);
			it->second.fn = nullptr;
			if (fn) {
				try {
					fn();
				}
				catch (...) {
					OutputDebugStringW(L"Timer callback threw");
				}
			}
		}
		else {
			const auto fn = it->second.fn;
			if (fn) {
				try {
					fn();
				}
				catch (...) {
					OutputDebugStringW(L"Timer callback threw");
				}
			}
		}
		for (auto& [k, v] : self->natives) InvalidateRect(v, nullptr, FALSE);
		return 0;
	}
	}
	return DefWindowProcW(hWnd, msg, wParam, lParam);
}

bool NumlRuntime::StartTimer(const NumlTimer* timer, int times, std::function<void()> fn) {
	auto it = timers.find(timer);
	if (it == timers.end()) return false;
	auto id = reinterpret_cast<UINT_PTR>(timer);
	if (!times) {
		KillTimer(it->second.hWnd, id);
		it->second.fn = nullptr;
		it->second.remainder = 0;
		return true;
	}
	else if (!SetTimer(it->second.hWnd, id, timer->GetInterval(), nullptr)) return false;
	it->second.fn = std::move(fn);
	it->second.remainder = times;
	return true;
}