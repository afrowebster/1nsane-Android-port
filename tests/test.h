#pragma once
/* a test is a program: CHECK failures are printed, test_done() gives the exit code */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int t_fail, t_n;
#define CHECK(c, ...) do { t_n++; if (!(c)) { t_fail++; printf("%s:%d: %s ", __FILE__, __LINE__, #c); printf(" " __VA_ARGS__); printf("\n"); } } while (0)
#define NEAR(a, b, eps) (fabs((double)(a) - (double)(b)) <= (eps))
static int test_done(const char *name) { printf("%-12s %d checks, %d failed\n", name, t_n, t_fail); return t_fail != 0; }
