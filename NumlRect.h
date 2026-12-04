#ifndef NUML_RECT_H
#define NUML_RECT_H

struct NumlPoint {
	int left = 0, top = 0;
};
struct NumlSize {
	int width = 0, height = 0;
};
struct NumlRect {
	NumlPoint point;
	NumlSize size;
};

#endif