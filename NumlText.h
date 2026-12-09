#ifndef NUML_TEXT_H
#define NUML_TEXT_H

#include <string>
#include "NumlElement.h"

class NumlText : public NumlItem {
public:
	NumlText() = default;
	explicit NumlText(std::string);
	const std::string& GetData() const;
	void SetData(const std::string&);
	const std::tuple<int, int, int>& GetColor() const;
	bool SetColor(const std::tuple<int, int, int>&);
private:
	std::string data;
	std::tuple<int, int, int> color = { 0, 0, 0 };
};

#endif