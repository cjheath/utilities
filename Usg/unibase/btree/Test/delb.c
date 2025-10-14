#include "bttest.h"

char	in[100];

main(argc,argv)
int argc;
char **argv;
{
	register BTREE *b;
	register j;
	struct	btreei i;
	FILE	*f;

	if (argc > 1 && (f = fopen(argv[1],"r")) == NULL) {
		printf("Can't open %s\n",argv[1]);
		exit(1);
	} else
		f = stdin;
	/*
	setbuf(stdout,Null);
	*/
	b = bt_open("btree",btcmp);
	bt_lock(b);
	while (fgets(in,100,f) != NULL) {
		char *r = rindex(in,'\n');

		if (r != 0)
			*r = '\0';
		for (j=0; j < BTKSIZ; j++)
			i.b_key[j] = 0;
		strncpy(i.b_key,in,BTKSIZ);
		if (bt_find(b,&i))
			bt_delete(b);
		else
			printf("Not found:%s\n",in);
	}
	bt_close(b);
}
#include	"util.c"
