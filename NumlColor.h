#ifndef NUML_COLOR_H
#define NUML_COLOR_H

struct NumlColor {
	int r = 0, g = 0, b = 0, a = 255;
	bool operator==(const NumlColor&) const = default;
};

#endif