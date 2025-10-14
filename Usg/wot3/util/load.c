/*
 *	Load the screen data structures from the .def file and
 *	set up everything related to them.
 */
#define		LOADSCR	1
#include	"../src/wot.h"

#define	NULL	0

field	*f;
struct	text	*text;
unsigned RECSIZ;		/* Total size of data */
int	NTEXT,NFIELD;		/* Number of these things */

opendb(p)
char	*p;
{
	register field	*d;
	unsigned s;
	int	btmatch();
	char	c;
	char	*seld;

	loadscr(p);
	/* These will give exceptions if files don't exist */
	datav = vl_open(p);
	b = bt_open(p,btmatch);

	/* Select data areas */
	if ((seld = calloc(RECSIZ,1)) == NULL)
		raise(class(ERRNO,errno),(char *)0);
	/* record space */
	if ((rec = calloc(RECSIZ,1)) == NULL)
		raise(class(ERRNO,errno),"rec calloc");
	if ((vrec = calloc(VRECSIZ,1)) == NULL)
		raise(class(ERRNO,errno),"vrec calloc");

	/*
	 *	Setup data areas
	 */
	for (s = 0, d = f; d < f+NFIELD; d++) {
		d->ptr = rec + s;
		d->sel = seld + s;
		s += d->sz + 1;		/* Space for null */
	}
	recno = 0L;
	return 1;
}

loadscr(p)
char	*p;
{
	char	*def;
	int	defd;
	int	fsize,tsize,dsize;
	char	*e, *strings;
	unsigned ss;
	long	size;
	struct	ltext	*l;
	struct	text	*t;

	if ((defd = open(def = mkfname(p,"",".def"),0)) < 0)
		raise(class(ERRNO,errno),def);

	size = lseek(defd,0L,2);
	lseek(defd,0L,0);

	if (read(defd,&NFIELD,sizeof(NFIELD)) != sizeof(NFIELD)
	 || read(defd,&NTEXT,sizeof(NTEXT)) != sizeof(NTEXT)
	 || read(defd,&RECSIZ,sizeof(RECSIZ)) != sizeof(RECSIZ))
		goto corrupt;

	f = (field *)malloc(fsize = NFIELD*sizeof(field));
	text = (struct text *)malloc(tsize = NTEXT*sizeof(struct text));

	if (f == NULL || text == NULL) {
	nocore:	close(defd);
		raise(class(ERRNO,errno),(char *)0);
	}

	if (read(defd,f,fsize) != fsize
	 || read(defd,text,tsize) != tsize)
		goto corrupt;

/*
{ register field *fp;
for (fp = f; fp < f+NFIELD; fp++)
diag("field %2d, was %d, is %d, dflt %d",fp-f,fp->wasx,fp->isx,fp->dfltx);
}
*/

	/* Read in rest of file (containing strings) */
	ss = size - lseek(defd,0L,1);	/* size of remainder */
	if ((strings = malloc(ss)) == NULL)
		goto nocore;
	e = strings + ss;
	if (read(defd,strings,ss) != ss)
		raise(E_CORRUPT,def);

	/* Link strings to text structures */
	for (t = text; t < text+NTEXT; t++) {
		int	o;

		l = (struct ltext *)t;
		o = l->so;
		if (o < 0 || o >= ss-1)
			goto corrupt;
		t->s = strings + o;
	}
	close(defd);
	return;
corrupt:
	raise(E_CORRUPT,def);
}
