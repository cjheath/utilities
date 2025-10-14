#include	<ctype.h>

#define	FONT0	"\033F0"
#define	FONT1	"\033F1"
#define	FONT2	"\033F2"
#define	ELS	"\033!"
#define	ELE	"\033\""

long	start = 100000,
	stop  = 101000,
	atol();

main(argc,argv)
char	**argv;
{
	register char *p;
	long	l;

	if (argc > 1) {
		p = argv[1];
		start = atol(p);
		while (isdigit(*p))
			p++;
		if (*p == '-')
			stop = atol(p+1);
	}
	for (l = start; l < stop; l++)
		label(l);
	printf(ELE);
	printf("\014");
}

prinit()
{
	printf(FONT0);
	printf(ELE);
}

label(l)
long	l;
{
	register short i;

	printf(FONT1);
	printf("(c) 1983");
	for (i=1; i > 0; i++)
		;
	printf("                                               ");
	for (i=1; i > 0; i++)
		;
	printf("(c) 1983\n");
	for (i=1; i > 0; i++)
		;
	printf(FONT0);
	for (i=1; i > 0; i++)
		;
	printf(ELS);
	printf("Users          WOT");
	for (i=1; i > 0; i++)
		;
	printf("   ");
	for (i=1; i > 0; i++)
		;
	printf("Users          WOT\n");
	for (i=1; i > 0; i++)
		;
	printf("Support");
	for (i=1; i > 0; i++)
		;
	printf("              ");
	for (i=1; i > 0; i++)
		;
	printf("Support\n");
	for (i=1; i > 0; i++)
		;
	printf("Group");
	printf(ELE);
	for (i=1; i > 0; i++)
		;
	printf(FONT1);
	printf("                  ");
	for (i=1; i > 0; i++)
		;
	printf("Serial  #%07ld",l);
	for (i=1; i > 0; i++)
		;
	printf(FONT0);
	for (i=1; i > 0; i++)
		;
	printf("      ");
	for (i=1; i > 0; i++)
		;
	printf(ELS);
	printf("Group");
	for (i=1; i > 0; i++)
		;
	printf(ELE);
	for (i=1; i > 0; i++)
		;
	printf(FONT1);
	for (i=1; i > 0; i++)
		;
	printf("                  ");
	for (i=1; i > 0; i++)
		;
	printf("Serial  #%07ld\n\n",l);
	for (i=1; i > 0; i++)
		;
	printf("Copying this diskette is prohibited except");
	for (i=1; i > 0; i++)
		;
	printf("                ");
	printf("Copying this diskette is prohibited except\n");
	for (i=1; i > 0; i++)
		;
	printf("in accordance with the license agreement.");
	for (i=1; i > 0; i++)
		;
	printf("                ");
	for (i=1; i > 0; i++)
		;
	printf("in accordance with the license agreement.\n");
	for (i=1; i > 0; i++)
		;
	printf("\n\n");
	for (i=1; i > 0; i++)
		;
}
