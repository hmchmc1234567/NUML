#include "NumlWindow.h"
#include <vector>
#include <string>
#include <memory>
#include <utility>
#include "NumlElement.h"
#include "NumlRuntime.h"

NumlWindow::NumlWindow() {
	SetWidth(300);
	SetHeight(300);
}
NumlWindow::NumlWindow(std::string id) : NumlItem(std::move(id)) {
	SetWidth(300);
	SetHeight(300);
}