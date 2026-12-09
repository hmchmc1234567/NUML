#include "NumlText.h"
#include <string>
#include <utility>
#include "NumlElement.h"
#include "NumlRuntime.h"

NumlText::NumlText(std::string id) : NumlItem(std::move(id)) {}

const std::string& NumlText::GetData() const {
	return data;
}
void NumlText::SetData(const std::string& newData) {
	data = newData;
}

const std::tuple<int, int, int>& NumlText::GetColor() const {
	return color;
}
bool NumlText::SetColor(const std::tuple<int, int, int>& newColor) {
	auto [r, g, b] = newColor;
	if (r < 0 || r > 255 || g < 0 || g > 255 || b < 0 || b > 255) return false;
	color = newColor;
	if (rt) rt->OnGeneralChanged(this);
	return true;
}