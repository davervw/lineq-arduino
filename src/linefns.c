// linefns.c
//
// lineq-arduino
// Copyright (c) 2026 by David R. Van Wagner
// MIT License

#include "linefns.h"
#include <limits.h>
#include <stdlib.h>
#include <memory.h>

static int parse_line_standard_form(const char* input, struct line* line);          // ax + by = c
static int parse_line_slope_intercept_form(const char* input, struct line* line);   // y = mx + b
static int parse_line_point_slope_form(const char* input, struct line* line);		// (y - y1) = m(x - x1)
static int parse_line_point_and_slope(const char* input, struct line* line);        // (x1, y1) m
static int parse_line_two_points(const char* input, struct line* line);				// (x1, y1) (x2, y2)
static int parse_line_point(const char* input, struct line* line);					// (x, y)

//static int get_next_token(const char** input, enum token_type& type, const char* token, size_t& token_size);
static int parse_whitespace(const char** input);                 // consumes any spaces and returns 1
static int parse_separator(const char** input);                  // consumes a comma and/or non-empty whitespaceand returns 1 if it matches expectations, otherwise returns 0
static int parse_symbol(const char** input, char symbol);        // consumes a character and returns 1 if it matches expectations, otherwise returns 0
static int parse_short(const char** input, short* value);        // consumes positive (default, sign not specified) or negative whole number and returns 1 if it matches expectations, otherwise returns 0
static int parse_value(const char** input, struct frac* value, int is_multiplier);  // consumes a whole number or fraction without punctuation and returns 1 if it matches expectations, otherwise returns 0
static int parse_point(const char** input, struct point* point); // consumes a point in the form (x, y) and returns 1 if it matches expectations, otherwise returns 0
static int parse_plus_or_minus(const char** input, short* sign); // consumes a '+' or '-' and returns 1 if it matches expectations, otherwise returns 0)

extern struct line parse_line(const char* input)
{
	struct line line;
	memset(&line, 0, sizeof(struct line));

	if (input == NULL || *input == '\0')
	{
		line.type = LINE_TYPE_NONE;
		return line;
	}

	if (parse_line_standard_form(input, &line) ||
		parse_line_slope_intercept_form(input, &line) ||
		parse_line_point_slope_form(input, &line) ||
		parse_line_point_and_slope(input, &line) ||
		parse_line_two_points(input, &line) ||
		parse_line_point(input, &line))
	{
		return line;
	}

	line.type = LINE_TYPE_NONE;
	return line;
}

static int parse_line_standard_form(const char* input, struct line* line)           // ax + by = c
{
	if (input == NULL)
		return 0;
	parse_whitespace(&input);
	if (!parse_value(&input, &line->a, 1))
		return 0;
	if (!parse_symbol(&input, 'x'))
		return 0;
	parse_whitespace(&input);
	short sign;
	if (!parse_plus_or_minus(&input, &sign))
		return 0;
	parse_whitespace(&input);
	if (!parse_value(&input, &line->b, 1))
		return 0;
	line->b.n *= sign;
	if (!parse_symbol(&input, 'y'))
		return 0;
	parse_whitespace(&input);
	if (!parse_symbol(&input, '='))
		return 0;
	parse_whitespace(&input);
	if (!parse_value(&input, &line->c, 0))
		return 0;
	parse_whitespace(&input);
	if (*input != '\0')
		return 0;
	if (line->a.n == 0 && line->b.n == 0)
		return 0;
	line->type = LINE_TYPE_STANDARD_FORM;

	// ax + by = c
	// by = -ax + c
	// y = (-a/b)x + (c/b)

	if (line->b.n == 0)
	{
		// With b = 0, ax = c, so x = c/a and the line is vertical.
		line->slope = (struct frac){ 0, 0 };
		line->y_intercept = (struct frac){ 0, 0 };
		line->point = (struct point){ frac_divide(line->c, line->a), (struct frac){ 0, 1 } };
	}
	else
	{
		line->slope = frac_divide(line->a, line->b);
		line->slope.n *= -1;
		line->y_intercept = frac_divide(line->c, line->b);
		line->point = (struct point){ (struct frac){ 0, 1 }, line->y_intercept };
	}

	return 1;
}

static int parse_line_slope_intercept_form(const char* input, struct line* line)    // y = mx + b
{
	if (input == NULL)
		return 0;
	parse_whitespace(&input);
	if (!parse_symbol(&input, 'y'))
		return 0;
	parse_whitespace(&input);
	if (!parse_symbol(&input, '='))
		return 0;
	parse_whitespace(&input);
	if (!parse_value(&input, &line->slope, 1))
		return 0;
	if (!parse_symbol(&input, 'x'))
		return 0;
	parse_whitespace(&input);
	short sign;
	if (!parse_plus_or_minus(&input, &sign))
		return 0;
	parse_whitespace(&input);
	if (!parse_value(&input, &line->y_intercept, 0))
		return 0;
	line->y_intercept.n *= sign;
	parse_whitespace(&input);
	if (*input != '\0')
		return 0;
	line->type = LINE_TYPE_SLOPE_INTERCEPT_FORM;

	// At x = 0, y = b.
	line->point = (struct point){ (struct frac){ 0, 1 }, line->y_intercept };
	return 1;
}

static int parse_line_point_slope_form(const char* input, struct line* line) 		// (y - y1) = m(x - x1)
{
	if (input == NULL)
		return 0;
	parse_whitespace(&input);
	int saw_paren = (*input == '(');
	if (saw_paren)
	{
		++input;
		parse_whitespace(&input);
	}
	if (!parse_symbol(&input, 'y'))
		return 0;
	parse_whitespace(&input);
	short sign;
	if (!parse_plus_or_minus(&input, &sign))
		return 0;
	parse_whitespace(&input);
	if (!parse_value(&input, &line->point.y, 0))
		return 0;
	line->point.y.n *= (-sign); // wanted minus, but if got opposite, then flip the sign of the value
	parse_whitespace(&input);
	if (saw_paren)
	{
		if (!parse_symbol(&input, ')'))
			return 0;
		parse_whitespace(&input);
	}
	if (!parse_symbol(&input, '='))
		return 0;
	parse_whitespace(&input);
	if (!parse_value(&input, &line->slope, 1))
		return 0;
	if (!parse_symbol(&input, '('))
		return 0;
	parse_whitespace(&input);
	if (!parse_symbol(&input, 'x'))
		return 0;
	parse_whitespace(&input);
	if (!parse_plus_or_minus(&input, &sign))
		return 0;
	parse_whitespace(&input);
	if (!parse_value(&input, &line->point.x, 0))
		return 0;
	line->point.x.n *= (-sign); // wanted minus, but if got opposite, then flip the sign of the value
	parse_whitespace(&input);
	if (!parse_symbol(&input, ')'))
		return 0;
	parse_whitespace(&input);
	if (*input != '\0')
		return 0;
	line->type = LINE_TYPE_POINT_SLOPE_FORM;

	// y - y1 = m(x - x1)
	// y = mx + (y1 - mx1)
	line->y_intercept = frac_subtract(
		line->point.y,
		frac_multiply(line->slope, line->point.x));
	return 1;
}

static int parse_point(const char** input, struct point* point)                     // (x, y)
{
	if (!parse_symbol(input, '('))
		return 0;
	parse_whitespace(input);
	if (!parse_value(input, &point->x, 0))
		return 0;
	parse_whitespace(input);
	if (!parse_symbol(input, ','))
		return 0;
	parse_whitespace(input);
	if (!parse_value(input, &point->y, 0))
		return 0;
	parse_whitespace(input);
	if (!parse_symbol(input, ')'))
		return 0;
	return 1;
}

static int parse_line_point_and_slope(const char* input, struct line* line)         // (x1, y1) m
{
	if (input == NULL)
		return 0;
	parse_whitespace(&input);
	if (!parse_point(&input, &line->point))
		return 0;
	if (!parse_separator(&input))
		return 0;
	if (!parse_value(&input, &line->slope, 0))
		return 0;
	parse_whitespace(&input);
	if (*input != '\0')
		return 0;
	line->type = LINE_TYPE_POINT_AND_SLOPE;

	// y = mx + b
	// b = y1 - mx1
	line->y_intercept = frac_subtract(
		line->point.y,
		frac_multiply(line->slope, line->point.x));
	return 1;
}

static int parse_line_two_points(const char* input, struct line* line)				// (x1, y1) (x2, y2)
{
	if (input == NULL)
		return 0;
	parse_whitespace(&input);
	if (!parse_point(&input, &line->point))
		return 0;
	if (!parse_separator(&input))
		return 0;
	if (!parse_point(&input, &line->point2))
		return 0;
	parse_whitespace(&input);
	if (*input != '\0')
		return 0;

	// Equal points represent only one point, not a line.
	if (frac_compare(line->point.x, line->point2.x) == 0 &&
		frac_compare(line->point.y, line->point2.y) == 0)
	{
		line->type = LINE_TYPE_POINT;
		line->point2 = (struct point){ (struct frac){ 0, 0 }, (struct frac){ 0, 0 } };
		line->slope = (struct frac){ 0, 0 };
		line->y_intercept = (struct frac){ 0, 0 };
		return 1;
	}

	line->type = LINE_TYPE_TWO_POINTS;

	// m = (y2 - y1) / (x2 - x1)
	struct frac delta_x = frac_subtract(line->point2.x, line->point.x);
	struct frac delta_y = frac_subtract(line->point2.y, line->point.y);
	if (delta_x.n == 0)
	{
		// Equal x-values make the line vertical, so the slope is undefined.
		line->slope = (struct frac){ 0, 0 };
		line->y_intercept = (struct frac){ 0, 0 };
	}
	else
	{
		line->slope = frac_divide(delta_y, delta_x);
		// b = y1 - mx1
		line->y_intercept = frac_subtract(
			line->point.y,
			frac_multiply(line->slope, line->point.x));
	}
	return 1;
}

static int parse_line_point(const char* input, struct line* line) 					// (x, y)
{
	if (input == NULL)
		return 0;
	parse_whitespace(&input);
	if (!parse_point(&input, &line->point))
		return 0;
	parse_whitespace(&input);
	if (*input != '\0')
		return 0;
	line->type = LINE_TYPE_POINT;
	line->slope = (struct frac){ 0, 0 };
	line->y_intercept = (struct frac){ 0, 0 };
	return 1;
}

static int parse_whitespace(const char** input)
{
	while (input != NULL && *input != NULL && **input == ' ')
		++(*input);
	return 1;
}

static int parse_separator(const char** input)
{
	if (input == NULL || *input == NULL)
		return 0;
	if (**input == ',')
	{
		++(*input);
		parse_whitespace(input);
		return 1;
	}
	else if (**input == ' ')
	{
		parse_whitespace(input);
		if (**input == ',')
		{
			++(*input);
			parse_whitespace(input);
		}
		return 1;
	}
	return 0;
}

static int parse_symbol(const char** input, char symbol)
{
	if (input == NULL || *input == 0)
		return 0;
	if (**input != symbol)
		return 0;
	++(*input);
	return 1;
}

static int parse_short(const char** input, short* value)						    // consumes positive (default, sign not specified) or negative whole number and returns 1 if it matches expectations, otherwise returns 0
{
	long n = 0;
	short s = +1;
	if (input == NULL || *input == NULL || **input == 0 || !(**input == '-' || (**input >= '0' && **input <= '9')))
		return 0;
	if (**input == '-' && ((*input)[1] >= '0' && (*input)[1] <= '9'))
	{
		s = -1;
		++(*input);
	}
	if (**input < '0' || **input > '9')
		return 0;
	while (**input >= '0' && **input <= '9')
	{
		n = n * 10 + (**input - '0');
		++(*input);
		if (s == -1 && n > -(long)SHRT_MIN)
			return 0;
		if (s == 1 && n > SHRT_MAX)
			return 0;
	}
	*value = (short)(n * s);
	return 1;
}

static int parse_value(const char** input, struct frac* value, int is_multiplier) 					    // whole number or fraction without additionalpunctuation
{
	if (input == NULL || *input == NULL || **input == 0)
		return 0;
	const char* save_input = *input;
	int saw_paren = (**input == '(');
	if (saw_paren)
		++(*input);
	if (!parse_short(input, &value->n))
	{
		if (!is_multiplier)
			return 0;
		*value = (struct frac) { 1, 1 }; // default to 1 if no value is specified
		*input = save_input;
		if (**input == '-')
		{
			value->n = -1;
			++(*input);
		}
		return 1;
	}
	value->d = 1;
	if (**input == '/')
	{
		if (!is_multiplier && saw_paren)
			return 0; // do not support extraneous parentheses around fractions in non-multiplier contexts
		++(*input);
		if (!parse_short(input, &value->d))
			return 0;
		if (value->d == 0)
			return 0;
	}
	if (saw_paren && !parse_symbol(input, ')'))
		return 0;
	return 1;
}

static int parse_plus_or_minus(const char** input, short* sign) // consumes a '+' or '-' and returns 1 if it matches expectations, otherwise returns 0)
{
	if (input == NULL || *input == NULL)
		return 0;
	if (**input != '+' && **input != '-')
		return 0;
	*sign = (**input == '-') ? -1 : +1;
	++(*input);
	return 1;
}
