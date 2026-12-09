#ifndef NUML_TIMER_H
#define NUML_TIMER_H

#include <functional>
#include "NumlElement.h"

class NumlTimer : public NumlResource {
public:
	NumlTimer() = default;
	explicit NumlTimer(std::string);
	unsigned int GetInterval() const;
	void SetInterval(unsigned int);
	bool Start(std::function<void()>);
	bool Repeat(int, std::function<void()>);
private:
	unsigned int interval = 1000;
	friend class NumlRuntime;
	NumlRuntime* rt = nullptr;
};

#endif