#define	LOADSCR	1

#include	"wot.h"

wrtscr(name)
char	*name;
{
	register fd;
	register char	*p;
	char	buf[2000];	/* buffer for the strings */
	struct	text	*t;

	if ((fd = creat(name,CRMODE)) < 0) {
		perror(name);
		return 0;
	}
	write(fd,&NFIELD,sizeof(NFIELD));
	write(fd,&NTEXT,sizeof(NTEXT));
	write(fd,&RECSIZ,sizeof(RECSIZ));
	write(fd,f,NFIELD*sizeof(field));
	/* Set up text stuff */
	for (p = buf, t = text; t < text+NTEXT; t++) {
		register char *q;
		register struct	ltext	*l;

		q = t->s;
		l = (struct ltext *)t;
		l->so = p - buf;
		while (*p++ = *q++);
	}
	write(fd,text,NTEXT*sizeof(struct text));
	write(fd,buf,p-buf);
	return 1;
}
