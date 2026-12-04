#include "NumlText.h"
#include "NumlElement.h"

NumlText::NumlText(std::string id) : NumlItem(std::move(id)) {}

const std::string& NumlText::GetData() const {
	return data;
}
void NumlText::SetData(const std::string& newData) {
	data = newData;
}