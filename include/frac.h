// frac.h
//
// lineq-arduino
// Copyright (c) 2026 by David R. Van Wagner
// MIT License

#pragma once
#ifdef __cplusplus
extern "C" {
#endif

struct frac
{
	short n; // numerator
	short d; // denominator
};

extern struct frac frac_add(struct frac a, struct frac b);
extern struct frac frac_subtract(struct frac a, struct frac b);
extern struct frac frac_multiply(struct frac a, struct frac b);
extern struct frac frac_divide(struct frac a, struct frac b);
extern struct frac frac_reduce(struct frac a);
extern double frac_to_double(struct frac value);
extern int frac_from_string(const char* text, struct frac* result);
extern const char* frac_to_string(struct frac a);
extern void frac_common_denominator(struct frac* a, struct frac* b);
extern short frac_compare(struct frac a, struct frac b); // returns -1 if a < b, 0 if a == b, 1 if a > b

#ifdef __cplusplus
}
#endif