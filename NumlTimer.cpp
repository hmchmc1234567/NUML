#define NOMINMAX

#include "NumlTimer.h"
#include <functional>
#include <algorithm>
#include <utility>
#include <Windows.h>
#include "NumlElement.h"
#include "NumlRuntime.h"

NumlTimer::NumlTimer(std::string id) : NumlResource(std::move(id)) {}

unsigned int NumlTimer::GetInterval() const {
	return interval;
}
void NumlTimer::SetInterval(unsigned int newInterval) {
	newInterval = std::max(newInterval, static_cast<unsigned int>(USER_TIMER_MINIMUM));
	newInterval = std::min(newInterval, static_cast<unsigned int>(USER_TIMER_MAXIMUM));
	interval = newInterval;
}

bool NumlTimer::Start(std::function<void()> fn) {
	if (!rt) return false;
	return rt->StartTimer(this, 1, std::move(fn));
}
bool NumlTimer::Repeat(int times, std::function<void()> fn) {
	if (!rt) return false;
	return rt->StartTimer(this, times, std::move(fn));
}