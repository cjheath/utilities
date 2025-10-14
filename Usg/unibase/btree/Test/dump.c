#include "btest.h"

main(argc,argv)
char	**argv;
{
	register BTREE	*b;
	char	*name = "btree";
	int	dsp();

	if (argc > 1)
		name = argv[1];
	b = bt_open(name);
	bt_struct(b,dsp);
	bt_close(b);
	exit(0);
}

dsp(b)
char	*b;
{
	register i;

	printf("'");
	for (i = 0; i < 20; i++)
		if (b[i] > ' ' && b[i] < 0177)
			printf("%c",b[i]);
		else
			printf(" ");
	printf("'");
	for (i = 0; i < 20; i++)
	{
		printf("%02x",b[i]);
		if ((i&03) == 0)
			printf(" ");
	}
	printf("\n");
}
