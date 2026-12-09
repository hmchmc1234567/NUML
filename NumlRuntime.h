#ifndef NUML_RUNTIME_H
#define NUML_RUNTIME_H

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN

#include <functional>
#include <unordered_map>
#include <Windows.h>
#include "NumlElement.h"
#include "NumlRoot.h"
#include "NumlWindow.h"
#include "NumlTimer.h"

struct ID2D1Factory;
struct IDWriteFactory;
struct IDWriteTextFormat;

class NumlRuntime {
public:
	NumlRuntime() = default;
	~NumlRuntime();
	NumlRuntime(const NumlRuntime&) = delete;
	NumlRuntime& operator=(const NumlRuntime&) = delete;
	bool Init();
	bool Realize(const NumlRoot*);
	void OnGeneralChanged(const NumlItem*);
	void OnGeometryChanged(const NumlItem*);
	void OnVisibleChanged(const NumlItem*);
	void Shutdown();
	int Run();
private:
	friend bool NumlTimer::Start(std::function<void()>);
	friend bool NumlTimer::Repeat(int, std::function<void()>);
	struct Slot;
	struct TimerReg {
		HWND hWnd = nullptr;
		int remainder = 0;
		std::function<void()> fn;
	};
	static Slot* GetSlot(HWND);
	static void SetSlot(HWND, Slot*);
	HWND CreateNative(const NumlWindow*, HWND);
	bool RealizeChildren(const NumlItem*, HWND);
	static LRESULT CALLBACK ChildProc(HWND, UINT, WPARAM, LPARAM);
	static LRESULT CALLBACK MsgHostProc(HWND, UINT, WPARAM, LPARAM);
	bool StartTimer(const NumlTimer*, int, std::function<void()>);
	bool shutdownOk = false;
	HWND globalMsgHost = nullptr;
	ID2D1Factory* factory = nullptr;
	IDWriteFactory* dwrite = nullptr;
	IDWriteTextFormat* textFormat = nullptr;
	HINSTANCE hInst = nullptr;
	std::unordered_map<const NumlWindow*, HWND> natives;
	std::unordered_map<const NumlItem*, HWND> owners;
	std::unordered_map<const NumlTimer*, TimerReg> timers;
	std::unordered_map<HWND, NumlWindow*> hWnds;
};

#endif