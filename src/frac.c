// frac.c
//
// lineq-arduino
// Copyright (c) 2026 by David R. Van Wagner
// MIT License

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "frac.h"
#include "gcf.h"

extern double frac_to_double(struct frac value)
{
	return value.d == 0 ? NAN : (double)value.n / value.d;
}

extern struct frac frac_add(struct frac a, struct frac b)
{
	a = frac_reduce(a);
	b = frac_reduce(b);
	frac_common_denominator(&a, &b);
	return frac_reduce((struct frac){a.n + b.n, a.d});
}

extern struct frac frac_subtract(struct frac a, struct frac b)
{
	a = frac_reduce(a);
	b = frac_reduce(b);
	frac_common_denominator(&a, &b);
	return frac_reduce((struct frac){a.n - b.n, a.d});
}

extern struct frac frac_multiply(struct frac a, struct frac b)
{
	a = frac_reduce(a);
	b = frac_reduce(b);
	short common1 = gcf(a.n, b.d);
	short common2 = gcf(b.n, a.d);
	return frac_reduce((struct frac){a.n/common1 * b.n/common2, b.d/common1 * a.d/common2});
}

extern struct frac frac_divide(struct frac a, struct frac b)
{
	if (b.n == 0)
		return (struct frac){0, 0};

	a = frac_reduce(a);
	b = frac_reduce(b);
	short common1 = gcf(a.n, b.n);
	short common2 = gcf(a.d, b.d);
	return frac_reduce((struct frac){a.n/common1 * b.d/common2, b.n/common1 * a.d/common2});
}

extern struct frac frac_reduce(struct frac a)
{
	short common = gcf(a.n, a.d);
	struct frac result = {a.n / common, a.d / common};
	if (result.d < 0 && result.d != SHRT_MIN && result.n != SHRT_MIN)
	{
		result.n = -result.n;
		result.d = -result.d;
	}
	return result;
}

extern void frac_common_denominator(struct frac* a, struct frac* b)
{
	short common = gcf(a->d, b->d);
	short a_scale = b->d / common;
	short b_scale = a->d / common;

	a->n *= a_scale;
	b->n *= b_scale;
	a->d *= a_scale;
	b->d = a->d;
}

extern short frac_compare(struct frac a, struct frac b)
{
	frac_common_denominator(&a, &b);
	if (a.n < b.n)
		return -1;
	else if (a.n > b.n)
		return 1;
	else
		return 0;
}

extern int frac_from_string(const char* text, struct frac* result)
{
	char* end;
	long numerator;
	long denominator;

	if (text == NULL || result == NULL)
		return 0;

	errno = 0;
	numerator = strtol(text, &end, 10);
	if (end == text || errno == ERANGE || numerator < SHRT_MIN || numerator > SHRT_MAX || *end != '/')
		return 0;

	const char* denominator_start = end + 1;
	errno = 0;
	denominator = strtol(denominator_start, &end, 10);
	if (end == denominator_start || errno == ERANGE || denominator < SHRT_MIN || denominator > SHRT_MAX || denominator == 0)
		return 0;

	while (isspace((unsigned char)*end))
		++end;
	if (*end != '\0')
		return 0;

	*result = (struct frac){(short)numerator, (short)denominator};
	return 1;
}

static char return_buffers[4][20]; // multiple buffers for multiple simultaneous outputs (reused!!!), and more than enough room for signed short bounds
static int return_buffer_index = -1;

extern const char* frac_to_string(struct frac a)
{
	return_buffer_index = (return_buffer_index + 1) % 4; // Rotate through buffers to avoid overwriting
	return_buffers[return_buffer_index][19] = '\0'; // Ensure null termination
	if (a.d == 1)
		snprintf(return_buffers[return_buffer_index], 20, "%d", a.n);
	else if (a.n == 0)
		snprintf(return_buffers[return_buffer_index], 20, "0");
	else
		snprintf(return_buffers[return_buffer_index], 20, "%d/%d", a.n, a.d);
	return return_buffers[return_buffer_index];
}
