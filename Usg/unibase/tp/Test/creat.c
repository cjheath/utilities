#include	<stdio.h>	
#include	"unibase.h"
#define	EXTERN	extern
#include	"tp.h"

Relation	r;
Attrib		attr[100];
char		*name;
int		dsize, kdsize, nindex;

main(argc,argv)
char	**argv;
{
	register Attrib	*a;
	register Record *rec;
	char	buf[80];

	if (argc < 2)
		exit(0);
	name = argv[1];
	for (a = attr; ask("attr name :",a->a_name,NAMSIZ); a++) {
		/*
		 *	Get domain
		 */
	dom:	ask("domain (s,l) ?",buf,1);
		switch(buf[0]) {
		case 'l':
			a->a_domain = TPLONG;
			a->a_msize = sizeof(long);
			break;
		case 's':
			a->a_msize = asknum("Max length :");
			break;
		default:
			goto dom;
		}
		/*
		 *	Get whether indexed
		 */
		if (yes("indexed ?")) {
			a->a_flag = TPINDEX;
			nindex++;
			if (yes("reverse sorting ?"))
				a->a_domain |= TPREVERSE;
			if (yes("unique values ?"))
				a->a_domain |= TPUNIQUE;
		} else
			a->a_flag = 0;
		a->a_offs = dsize;
		dsize += a->a_msize;
		if (a->a_flag & TPINDEX) {
			a->a_key = kdsize;
			kdsize += a->a_msize;
		}
	}
	r.r_attr = attr;
	r.r_nattr = a - attr;
	r.r_rmax = dsize;
	r.r_kmax = kdsize;
	r.r_nindex = nindex;
	rec = tp_make("",name,&r);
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
