#ifndef NUML_ELEMENT_H
#define NUML_ELEMENT_H

#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "NumlRect.h"

class NumlElement {
public:
	virtual ~NumlElement() = default;
	const std::string& GetId() const;
protected:
	NumlElement() = default;
	explicit NumlElement(std::string);
private:
	std::string id;
};
class NumlResource : public NumlElement {
protected:
	NumlResource() = default;
	explicit NumlResource(std::string);
};
class NumlItem : public NumlElement {
public:
	NumlItem* AddChild(std::unique_ptr<NumlItem>);
	const std::vector<std::unique_ptr<NumlItem>>& GetChildren() const;
	NumlResource* AddResource(std::unique_ptr<NumlResource>);
	const std::vector<std::unique_ptr<NumlResource>>& GetResources() const;
	const NumlRect& GetRect() const;
	const NumlPoint& GetPoint() const;
	const NumlSize& GetSize() const;
	int GetLeft() const;
	int GetTop() const;
	int GetWidth() const;
	int GetHeight() const;
	void SetRect(const NumlRect&);
	void SetPoint(const NumlPoint&);
	void SetSize(const NumlSize&);
	void SetLeft(int);
	void SetTop(int);
	void SetWidth(int);
	void SetHeight(int);
	bool GetVisible() const;
	void SetVisible(bool);
protected:
	NumlItem() = default;
	explicit NumlItem(std::string);
private:
	friend class NumlRuntime;
	NumlRuntime* rt = nullptr;
	NumlRect rect;
	bool visible = true;
	std::vector<std::unique_ptr<NumlItem>> children;
	std::vector<std::unique_ptr<NumlResource>> resources;
};

#endif