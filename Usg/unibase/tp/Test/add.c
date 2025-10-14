#include	<stdio.h>	
#include	"unibase.h"
#define	EXTERN	extern
#include	"tp.h"

#define		BUFS	80
char		*name;
int		dsize, kdsize, nindex;

main(argc,argv)
char	**argv;
{
	Relation	*r;
	register Attrib	*a;
	register Record *rec;
	register i;
	char	buf[BUFS];
	long	l;

	if (argc < 2)
		exit(0);
	rec = tp_open("",name = argv[1],0);
	r = rec->rec_r;
	/*
	 *	Open all fields
	 */
	for (a = r->r_attr; a < r->r_attr+r->r_nattr; a++)
		tp_fopen(rec,a->a_name);
	while (yes("Another record ?")) {
		tp_new(rec);
		for (a = r->r_attr; a < r->r_attr+r->r_nattr; a++) {
			printf("%12.*s",NAMSIZ,a->a_name);
			i = ask("\t : ",buf,BUFS);
			if ((a->a_domain&~TPUNIQUE) == TPLONG) {
			       l = atol(buf);
			       tp_fput(rec,a-r->r_attr+1,(var *)l,sizeof(long));
			} else
			       tp_fput(rec,a-r->r_attr+1,buf,i);
		}
	}
	tp_close(rec);
}

ask(prom,buf,n)
char	*prom, *buf;
{
	register c, i = 0;

	printf(prom);
	while (i < n && (c = getchar()) != '\n')
		buf[i++] = c;
	while (c != '\n')
		c = getchar();
	return i;
}

yes(prom)
char	*prom;
{
	char	b[2];

loop:	if (!ask(prom,b,1))
		goto loop;
	if (*b == 'y' || *b == 'Y')
		return 1;
	if (*b == 'n' || *b == 'N')
		return 0;
	goto loop;
}

asknum(prom)
char	*prom;
{
	char	buf[20];
	int	i;

loop:	i = ask(prom,buf,20);
	buf[i] = 0;
	if (!i || (buf[0] < '0' && buf[0] > '9'))
		goto loop;
	return atoi(buf);
}
