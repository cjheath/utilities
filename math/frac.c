/*
 * given a number, v, this function outputs two integers, d and n,
 * such that v = n / d, to accuracy epsilon = | (v - n/d) / v | <= error
 * 
 * input: v = decimal number you want replaced by fraction.
 *	  error = accuracy to which the fraction should represent v.
 * 
 * output:  n = numerator of representing fraction.
 *	    d = denominator of representing fraction.
 * 
 * return value:  -1.0 if (v < MIN || v > MAX || error < 0.0)
 *			| (v - n/d) / v | otherwise.
 * 
 * Note:  This program only works for positive numbers, v.
 * 
 * reference:  Jerome Spanier and Keith B. Oldham, "An Atlas
 *	of Functions," Springer-Verlag, 1987, pp. 665-7.
 */
#include	<stdio.h>

/*
 *	The following values are used to test for too small
 *	and too large values of v for an integer fraction to represent.
 *	These values are currently set for the amdal 5890.
 */
#define MAX 4.0e+10
#define MIN 3.0e-10
#define	swap_int(i, j)	((i) ^= (j), (j) ^= (i), (i) ^= (j))

#if	defined(__STDC__)
double
frac(double v, int* n, int* d, double error)
#else
double
frac(v, n, d, error)
double v, error;
int *n, *d;
#endif
{
	int D, N, t;
	double epsilon, r, m, fabs();

	if (v < MIN || v > MAX || error < 0.0)
		return(-1.0);
	*d = D = 1;
	*n = (int)v;
	N = (*n) + 1;

	for (;;)
	{
		r = 0.0;
		if (v*(*d) != (double)(*n))
		{
			r = (N - v*D)/(v*(*d) - (*n));
			if (r <= 1.0)
			{
				swap_int(N, *n);
				swap_int(D, *d);
			}
		}
		printf("%d/%d", *n, *d);
		epsilon = fabs(1.0 - (*n)/(v*(*d)));
		if (epsilon > error)
		{
			m = 1.0;
			do {
				m *= 10.0;
			} while (m*epsilon < 1.0);
			epsilon = 1.0/m * ((int)(0.5 + m*epsilon));
		}
		printf("	epsilon = %e\n", epsilon);
		if (epsilon <= error)
			return(epsilon);
		if (r == 0.0)
			return 0;

		if (r <= 1.0)
			r = 1.0/r;
		/* printf("r = %d\n", (int)r); */
		N += (*n)*(int)r;
		D += (*d)*(int)r;
		(*n) += N;
		(*d) += D;
	}
}

/*
 *	The following program calls frac.c and determines several rational
 *	approximations for pi.
 *	
 *	cc -o frac frac.c -lm
 *	frac 3.1415926535
 *	3/1	epsilon = 5.000000e-02
 *	22/7	epsilon = 4.000000e-04
 *	355/113	epsilon = 8.000000e-08
 *	104348/33215	epsilon = 1.000000e-10
 *	208341/66317	epsilon = 1.000000e-11
 *
 *	frac 3.1415926535 1.0e-12
 *	3/1	epsilon = 5.000000e-02
 *	22/7	epsilon = 4.000000e-04
 *	355/113	epsilon = 8.000000e-08
 *	104348/33215	epsilon = 1.000000e-10
 *	208341/66317	epsilon = 1.000000e-11
 *	1354394/431117	epsilon = 7.682231e-13
 *	
 *	If you have any other questions, just send me mail.
 *	
 *				Robert J. Craig
 *				AT&T Bell Laboratories
 *				1200 East Naperville Road
 *				Naperville, IL 60566-7045
 */	
#include	<stdlib.h>

#if	defined(__STDC__)
main(int argc, char** argv)
#else
main(argc, argv)
int argc;
char** argv;
#endif
{
	double	error = 1.0e-10;
	int	n, d;

	if (argc == 2)
		frac(atof(argv[1]), &n, &d, error);
	else if (argc == 3)
		frac(atof(argv[1]), &n, &d, atof(argv[2]));
	else
		printf("Usage: %s real_number [ epsilon ]\n", argv[0]);
}
