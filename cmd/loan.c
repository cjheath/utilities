/*
 *	Loan repayment program.
 *	This program accepts (as arguments) information about annual interest
 *	rate, number of periods, periodic payment and present value. 
 */

#include	<stdio.h>
#include	<math.h>

#define	AIR	0	/* Annual interest rate */
#define	NP	1	/* Number of payments */
#define	PV	2	/* Present value */
#define	PMT	3	/* Periodic payment */

void		usage();
double		calc_periods();
double		calc_pmt();
double		calc_pv();
extern void	exit();

main(argc, argv)
int	argc;
char	*argv[];
{
	double	var[4];		/* Variables, indexed */
	double	result;		/* The result */
	int	unknown = 0;	/* What we're looking for */
	int	i;		/* Loop variable */

	if (argc != 5)
		usage(argv[0]);	/* NOTREACHED */
	
	for (i = 1; i < argc; i++)
	{
		/*
		 *	Check to see if this is what we're going to find
		 *	(denoted by a "-")
		 */
		if ((strcmp(argv[i], "-") == 0))
		{
			/*
			 *	We can't find the interest rate
			 *	(i.e. the first argument).
			 *	Also, only one unknown is allowed.
			 */
			if (i == 1 || unknown)
				usage(argv[0]);	/* NOTREACHED */

			/*
			 *	Calculate the index ito the var array
			 *	(will range from 1 to 3)
			 */
			unknown = i - 1;
		}
		else
		{
			if (sscanf(argv[i], "%lf", &var[i - 1]) != 1)
				usage(argv[0]);	/* NOTREACHED */
		}
	}

	/*
	 *	Check to see that there was an unknown
	 */
	if (unknown == 0)
		usage(argv[0]);	/* NOTREACHED */

	switch (unknown)
	{
	case NP:
		result = calc_periods(var[AIR], var[PV], var[PMT]);
		break;

	case PMT:
		result = calc_pmt(var[AIR], var[NP], var[PV]);
		break;

	case PV:
		result = calc_pv(var[AIR], var[NP], var[PMT]);
		break;
	}

	printf("%.2f\n", result);

	exit(0);	/* NOTREACHED */
}

double
calc_periods(air, pv, pmt)
double	air;	/* Annual interest rate */
double	pmt;
double	pv;
{
	double	mir;	/* Monthly interest rate as a decimal */

	mir = air / 1200;

	return -(log(1 - mir * pv / pmt) / log(1 + mir));
}

double
calc_pv(air, np, pmt)
double	air;	/* Annual interest rate */
double	np;
double	pmt;
{
	double	mir;

	mir = air / 1200;

	return -(pmt * (1 - pow(1 + mir, -np)) / mir);
}

double
calc_pmt(air, np, pv)
double	air;	/* Annual interest rate */
double	np;
double	pv;
{
	double	mir;

	mir = air / 1200;

	return -(pv * mir / (1 - pow(1 + mir, -np)));
}

static void
usage(s)
char	*s;
{
	fprintf(stderr, "Usage: %s i n pv pmt\n\n", s);
	fprintf(stderr, "       where i   = Annual interest rate\n");
	fprintf(stderr, "       where n   = Number of payments\n");
	fprintf(stderr, "       where pv  = Present value\n");
	fprintf(stderr, "       where pmt = Periodic payment amount\n\n");
	fprintf(stderr, "Exactly one of i, pv or pmt must be replaced by ");
	fprintf(stderr, "a dash to denote the unknown.\n");

	exit(1);	/* NOTREACHED */
}
