#ifndef NUML_TEXT_H
#define NUML_TEXT_H

#include <string>
#include "NumlElement.h"
#include "NumlColor.h"

class NumlText : public NumlItem {
public:
	NumlText() = default;
	explicit NumlText(std::string);
	const std::string& GetData() const;
	void SetData(const std::string&);
	const NumlColor& GetColor() const;
	bool SetColor(const NumlColor&);
private:
	std::string data;
	NumlColor color = { 0, 0, 0, 255 };
};

#endif