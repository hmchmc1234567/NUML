#ifndef NUML_ROOT_H
#define NUML_ROOT_H

#include <string>
#include <unordered_map>
#include "NumlElement.h"

class NumlRoot : public NumlItem {
public:
	NumlRoot() = default;
	const NumlRect& GetRect() const = delete;
	const NumlPoint& GetPoint() const = delete;
	const NumlSize& GetSize() const = delete;
	int GetLeft() const = delete;
	int GetTop() const = delete;
	int GetWidth() const = delete;
	int GetHeight() const = delete;
	void SetRect(const NumlRect&) = delete;
	void SetPoint(const NumlPoint&) = delete;
	void SetSize(const NumlSize&) = delete;
	void SetLeft(int) = delete;
	void SetTop(int) = delete;
	void SetWidth(int) = delete;
	void SetHeight(int) = delete;
	bool GetVisible() const = delete;
	void SetVisible(bool) = delete;
};

#endif