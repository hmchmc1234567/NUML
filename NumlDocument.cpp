#include "NumlDocument.h"
#include <memory>
#include <unordered_map>
#include "NumlRoot.h"

NumlDocument::NumlDocument() : root(std::make_unique<NumlRoot>()) {}
NumlRoot* NumlDocument::GetRoot() const {
	return root.get();
}
NumlElement* NumlDocument::GetElementById(const std::string& id) const {
	auto it = idTable.find(id);
	if (it == idTable.end()) return nullptr;
	return it->second;
}
[[nodiscard]] bool NumlDocument::AddElementById(NumlElement* elem) {
	auto [it, ok] = idTable.emplace(elem->GetId(), elem);
	return ok;
}