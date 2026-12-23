// plot_line_text.c
//
// lineq-arduino
// Copyright (c) 2026 by David R. Van Wagner
// MIT License

#ifndef _WIN32
#include <math.h>
#include <stdio.h>

#include "plot_line.h"

#define PLOT_HALF_SIZE 10
#define PLOT_SIZE (PLOT_HALF_SIZE * 2 + 1)

static int frac_to_int(struct frac value)
{
	return value.d == 1 ? value.n : 0;
}

static int point_is_on_line(struct line line, int x, int y)
{
	if (line.type == LINE_TYPE_POINT)
	{
		if (line.point.x.d == 0 || line.point.y.d == 0)
			return 0;

		double point_x = frac_to_double(line.point.x);
		double point_y = frac_to_double(line.point.y);
		if (point_x < -PLOT_HALF_SIZE || point_x > PLOT_HALF_SIZE ||
			point_y < -PLOT_HALF_SIZE || point_y > PLOT_HALF_SIZE)
			return 0;

		return lround(point_x) == x && lround(point_y) == y;
	}

	if (line.type == LINE_TYPE_STANDARD_FORM)
	{
		struct frac ax = frac_multiply(line.a, (struct frac) { (short)x, 1 });
		struct frac by = frac_multiply(line.b, (struct frac) { (short)y, 1 });
		return frac_compare(frac_add(ax, by), line.c) == 0;
	}

	if (line.type == LINE_TYPE_TWO_POINTS)
	{
		struct frac px = frac_reduce(line.point.x);
		struct frac py = frac_reduce(line.point.y);
		struct frac px2 = frac_reduce(line.point2.x);
		struct frac py2 = frac_reduce(line.point2.y);

		if (px.d == 1 && px.n == x && py.d == 1 && py.n == y)
			return 1;
		if (px2.d == 1 && px2.n == x && py2.d == 1 && py2.n == y)
			return 1;
	}

	if (line.type == LINE_TYPE_NONE)
		return 0;

	if (line.type == LINE_TYPE_TWO_POINTS)
	{
		struct frac dx1 = frac_reduce(line.point2.x);
		dx1 = frac_subtract(dx1, line.point.x);
		if (dx1.n == 0)
		{
			struct frac px = frac_reduce(line.point.x);
			return px.d == 1 && px.n == x;
		}

		struct frac dy = frac_subtract(line.point2.y, line.point.y);
		struct frac dx = frac_subtract(line.point2.x, line.point.x);
		struct frac left = frac_multiply(dy, (struct frac) { (short)(x - frac_to_int(line.point.x)), 1 });
		struct frac expected = frac_add(line.point.y, frac_divide(left, dx));
		return expected.d == 1 && expected.n == y;
	}

	struct frac base_y;
	if (line.type == LINE_TYPE_POINT_AND_SLOPE || line.type == LINE_TYPE_POINT_SLOPE_FORM)
		base_y = line.point.y;
	else
		base_y = line.y_intercept;

	struct frac dx;
	if (line.type == LINE_TYPE_POINT_AND_SLOPE || line.type == LINE_TYPE_POINT_SLOPE_FORM)
	{
		dx = (struct frac){ (short)x, 1 };
		dx = frac_subtract(dx, line.point.x);
	}
	else
	{
		dx = (struct frac){ (short)x, 1 };
	}

	struct frac expected = frac_add(frac_multiply(line.slope, dx), base_y);
	return expected.d == 1 && expected.n == y;
}

void plot_line(struct line line)
{
	for (int row = 0; row < PLOT_SIZE; ++row)
	{
		int y = PLOT_HALF_SIZE - row;
		for (int column = 0; column < PLOT_SIZE; ++column)
		{
			int x = column - PLOT_HALF_SIZE;

			if (point_is_on_line(line, x, y))
				putchar('*');
			else if (x == 0 && y == 0)
				putchar('+');
			else if (y == 0)
				putchar('-');
			else if (x == 0)
				putchar('|');
			else
				putchar(' ');
		}
		putchar('\n');
	}
}
#endif
