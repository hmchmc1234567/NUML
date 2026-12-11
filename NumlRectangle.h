#ifndef NUML_RECTANGLE_H
#define NUML_RECTANGLE_H

#include <string>
#include "NumlElement.h"
#include "NumlColor.h"

class NumlRectangle : public NumlItem {
public:
	NumlRectangle() = default;
	explicit NumlRectangle(std::string);
	const NumlColor& GetColor() const;
	bool SetColor(const NumlColor&);
	int GetBorderWidth() const;
	bool SetBorderWidth(int);
	const NumlColor& GetBorderColor() const;
	bool SetBorderColor(const NumlColor&);
	int GetBorderRadius() const;
	bool SetBorderRadius(int);
private:
	NumlColor color = { 255, 255, 255, 255 };
	int borderWidth = 0;
	NumlColor borderColor = { 0, 0, 0, 255 };
	int borderRadius = 0;
};

#endif