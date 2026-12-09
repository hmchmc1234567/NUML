#ifndef NUML_RECTANGLE_H
#define NUML_RECTANGLE_H

#include <tuple>
#include <string>
#include "NumlElement.h"

class NumlRectangle : public NumlItem {
public:
	NumlRectangle() = default;
	explicit NumlRectangle(std::string);
	const std::tuple<int, int, int>& GetColor() const;
	bool SetColor(const std::tuple<int, int, int>&);
private:
	std::tuple<int, int, int> color = { 255, 255, 255 };
};

#endif