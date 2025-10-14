#include	<stdio.h>
#include	<stdlib.h>
#include	<string.h>

/*
 *	Produce a range of numbers.
 *
 *	Author: Clifford Heath, Hewlett Packard Australian Software Operation.
 *		(uucp, mail: [hpfcla!]hpausla!cjh, ACSnet: cjh@hpausla.oz)
 */
int
main(int argc, char** argv)
{
	int	digits = 0;
	int	start = 1;
	int	end = 0X7FFFFFFF;
	int	step = 1;

	if (argc > 1
	 && (argv[1][0] < '0' || argv[1][0] > '9')
	 && argv[1][0] != '-')
	{
		printf("Usage: range [start [ end [ step ] ]\n");
		exit(1);
	}

	if (argc > 1)
	{
		if (strlen(argv[1]) > 1
		 && argv[1][0] == '0')
		 	digits = strlen(argv[1]);

		start = atoi(argv[1]);
	}
	if (argc > 2)
		end = atoi(argv[2]);
	if (argc > 3)
	{
		step = atoi(argv[3]);
		if (step == 0)
		{
			printf("Step?\n");
			exit(1);
		}
	}

	if (start > end && step > 0
	 || start < end && step < 0)
		step = -step;

	while (step > 0 && start <= end
	    || step < 0 && start >= end)
	{
		if (digits)
			printf("%0*d\n", digits, start);
		else
			printf("%d\n", start);
		start += step;
	}
	exit(0);
}
