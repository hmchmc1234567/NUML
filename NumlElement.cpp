#include "NumlElement.h"
#include <vector>
#include <memory>
#include <utility>
#include "NumlRect.h"
#include "NumlRuntime.h"

NumlElement::NumlElement(std::string id) : id(std::move(id)) {}

const std::string& NumlElement::GetId() const {
	return id;
}

NumlResource::NumlResource(std::string id) : NumlElement(std::move(id)) {}
NumlItem::NumlItem(std::string id) : NumlElement(std::move(id)) {}

const NumlRect& NumlItem::GetRect() const {
	return rect;
}
const NumlPoint& NumlItem::GetPoint() const {
	return rect.point;
}
const NumlSize& NumlItem::GetSize() const {
	return rect.size;
}
int NumlItem::GetLeft() const {
	return rect.point.left;
}
int NumlItem::GetTop() const {
	return rect.point.top;
}
int NumlItem::GetWidth() const {
	return rect.size.width;
}
int NumlItem::GetHeight() const {
	return rect.size.height;
}

NumlItem* NumlItem::AddChild(std::unique_ptr<NumlItem> child) {
	NumlItem* raw = child.get();
	children.push_back(std::move(child));
	return raw;
}
const std::vector<std::unique_ptr<NumlItem>>& NumlItem::GetChildren() const {
	return children;
}
NumlResource* NumlItem::AddResource(std::unique_ptr<NumlResource> child) {
	NumlResource* raw = child.get();
	resources.push_back(std::move(child));
	return raw;
}
const std::vector<std::unique_ptr<NumlResource>>& NumlItem::GetResources() const {
	return resources;
}

bool NumlItem::SetRect(const NumlRect& newRect) {
	if (newRect.size.width < 0 || newRect.size.height < 0) return false;
	rect = newRect;
	if (rt) rt->OnGeometryChanged(this);
	return true;
}
void NumlItem::SetPoint(const NumlPoint& newPoint) {
	rect.point = newPoint;
	if (rt) rt->OnGeometryChanged(this);
}
bool NumlItem::SetSize(const NumlSize& newSize) {
	if (newSize.width < 0 || newSize.height < 0) return false;
	rect.size = newSize;
	if (rt) rt->OnGeometryChanged(this);
	return true;
}
void NumlItem::SetLeft(int newLeft) {
	rect.point.left = newLeft;
	if (rt) rt->OnGeometryChanged(this);
}
void NumlItem::SetTop(int newTop) {
	rect.point.top = newTop;
	if (rt) rt->OnGeometryChanged(this);
}
bool NumlItem::SetWidth(int newWidth) {
	if (newWidth < 0) return false;
	rect.size.width = newWidth;
	if (rt) rt->OnGeometryChanged(this);
	return true;
}
bool NumlItem::SetHeight(int newHeight) {
	if (newHeight < 0) return false;
	rect.size.height = newHeight;
	if (rt) rt->OnGeometryChanged(this);
	return true;
}

bool NumlItem::GetVisible() const {
	return visible;
}
void NumlItem::SetVisible(bool newVisible) {
	visible = newVisible;
	if (rt) rt->OnVisibleChanged(this);
}