#include "NumlRectangle.h"
#include <utility>
#include <string>
#include "NumlRuntime.h"
#include "NumlColor.h"

NumlRectangle::NumlRectangle(std::string id) : NumlItem(std::move(id)) {}

const NumlColor& NumlRectangle::GetColor() const {
	return color;
}
bool NumlRectangle::SetColor(const NumlColor& newColor) {
	auto [r, g, b, a] = newColor;
	if (r < 0 || r > 255 || g < 0 || g > 255 || b < 0 || b > 255 || a < 0 || a > 255) return false;
	color = newColor;
	if (rt) rt->OnGeneralChanged(this);
	return true;
}
int NumlRectangle::GetBorderWidth() const {
	return borderWidth;
}
bool NumlRectangle::SetBorderWidth(int newBorderWidth) {
	if (newBorderWidth < 0) return false;
	borderWidth = newBorderWidth;
	if (rt) rt->OnGeneralChanged(this);
	return true;
}
const NumlColor& NumlRectangle::GetBorderColor() const {
	return borderColor;
}
bool NumlRectangle::SetBorderColor(const NumlColor& newBorderColor) {
	auto [r, g, b, a] = newBorderColor;
	if (r < 0 || r > 255 || g < 0 || g > 255 || b < 0 || b > 255 || a < 0 || a > 255) return false;
	borderColor = newBorderColor;
	if (rt) rt->OnGeneralChanged(this);
	return true;
}
int NumlRectangle::GetBorderRadius() const {
	return borderRadius;
}
bool NumlRectangle::SetBorderRadius(int newBorderRadius) {
	if (newBorderRadius < 0) return false;
	borderRadius = newBorderRadius;
	if (rt) rt->OnGeneralChanged(this);
	return true;
}