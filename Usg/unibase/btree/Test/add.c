#include	"btest.h"
#include	<stdio.h>

char	in[100];

main(argc,argv)
char	**argv;
{
	BTREE	*b;
	int	j;
	struct	btreei	i;
	FILE	*f;
	char	*name = "btree";

	if (argc > 2)
	{
		name = *++argv;
		argc--;
	}
	if (argc > 1 && (f = fopen(argv[1],"r")) == NULL)
	{
		printf("Can't open %s\n",argv[1]);
		exit(1);
	}
	else
		f = stdin;
	/*
	setbuf(stdout,NULL);
	 */
	b = bt_open(name,bt_cmp);
	bt_lock(b);
	while (fgets(in,100,f) != NULL) {
		char *r;
		
		r = strrchr(in,'\n');
		if (r != 0)
			*r = '\0';
		for (j = 0; j < BTKSIZ; j++)
			i.b_key[j] = 0;
		strncpy(i.b_key,in,BTKSIZ);
		if (!bt_add(b,&i))
			printf("Duplicate:%s\n",in);
	}
	bt_close(b);
}
