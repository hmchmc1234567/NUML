#include "NumlRectangle.h"
#include <utility>
#include <string>
#include <tuple>
#include "NumlRuntime.h"

NumlRectangle::NumlRectangle(std::string id) : NumlItem(std::move(id)) {}

const std::tuple<int, int, int>& NumlRectangle::GetColor() const {
	return color;
}
bool NumlRectangle::SetColor(const std::tuple<int, int, int>& newColor) {
	auto [r, g, b] = newColor;
	if (r < 0 || r > 255 || g < 0 || g > 255 || b < 0 || b > 255) return false;
	color = newColor;
	if (rt) rt->OnGeneralChanged(this);
	return true;
}