#ifndef NUML_DOCUMENT_H
#define NUML_DOCUMENT_H

#include <memory>
#include <string>
#include <unordered_map>
#include "NumlElement.h"
#include "NumlRoot.h"

class NumlDocument {
public:
	NumlDocument();
	NumlRoot* GetRoot() const;
	NumlElement* GetElementById(const std::string&) const;
	template<typename T>
	T* GetElementById(const std::string& id) const {
		auto* elem = GetElementById(id);
		return dynamic_cast<T*>(elem);
	}
	[[nodiscard]] bool AddElementById(NumlElement*);
private:
	std::unique_ptr<NumlRoot> root;
	std::unordered_map<std::string, NumlElement*> idTable;
};

#endif