// gcf.c
//
// lineq-arduino
// Copyright (c) 2026 by David R. Van Wagner
// MIT License

#include <stdlib.h>

short gcf(short a, short b)
{
    a = abs(a);
    b = abs(b);

    if (a == 0)
        return b;
    if (b == 0)
		return a;

    while (1)
    {
        short r = a % b;
        if (r == 0)
            return b;
        a = b;
        b = r;
	}
}