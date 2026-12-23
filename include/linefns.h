// linefns.h
//
// lineq-arduino
// Copyright (c) 2026 by David R. Van Wagner
// MIT License

#pragma once

#include "frac.h"

#ifdef __cplusplus
extern "C" {
#endif

	enum line_type
	{
		LINE_TYPE_NONE = 0,
		LINE_TYPE_STANDARD_FORM,
		LINE_TYPE_SLOPE_INTERCEPT_FORM,
		LINE_TYPE_POINT_SLOPE_FORM,
		LINE_TYPE_POINT_AND_SLOPE,
		LINE_TYPE_TWO_POINTS,
		LINE_TYPE_POINT, // a degenerate line that is just a point
	};

	struct point
	{
		struct frac x;
		struct frac y;
	};

	struct line
	{
		enum line_type type;
		struct point point;
		struct frac slope;
		struct frac y_intercept;
		struct frac a;
		struct frac b;
		struct frac c;
		struct point point2;
	};

	extern struct line parse_line(const char* input);

#ifdef __cplusplus
}
#endif
