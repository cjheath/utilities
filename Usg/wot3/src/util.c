#include	"wot.h"

int	foundattrib = A_UNDER;

#ifdef	unix
interrupt()
{
	signal(SIGINT,SIG_IGN);		/* Don't be deterred */
	finish();
	exit(0);
}
#endif

init()
{
	register char *p;
	register i,c;
	int	btmatch();
	char	*data;

	db_init();

	p = getenv("WOT");
	if (p == 0)
		p = "phone";
	dbname = p;

	/*	#ifdef	LOADSCR	*/
	data = mkfname(p,"",".def");
	if ((i = open(data,RWMODE)) < 0)
		raise(class(ERRNO,errno),data);
	close(i);
	free(data);
	/*	#endif		*/

	data = mkfname(p,"",".dta");
	if ((i = open(data,RWMODE)) < 0) {
		arg = 0;
		scr_flush();
		write(2,"Create ",7);
		write(2,p,strlen(p));
		write(2," data files ? ",14);
		c = kb();
		if (c != 'y' && c != 'Y') {
			mv_cur(LINES-1,0);
			scr_end();
			exit(0);
		}
		arg = "";
		write(2,"Yes\r\n",5);
		datav = vl_creat(data,VLINCR);
		b = bt_creat(p,btmatch);
		vl_close(datav);
		bt_close(b);
		startcom = 'a';
		arg = 0;
		scr_clear();
	} else
		close(i);
	opendb(p);
#ifndef LOCKING
	vl_lock(datav);
	bt_lock(b);
#endif

	scr_clear();
	indexdefault();
	showtext();
	forgetrec();
}

finish()
{
	if (b)
		bt_close(b);
	if (datav)
		vl_close(datav);
	mv_cur(LINES-1,0);
	scr_end();
}

/*
 *	Allow user to change all fields
 */
change()
{
	register field	*fp, *fj, *ft;
	register c;
	register min, d;

#define abs(a)			((a) > 0?(a):-(a))
#define dist(y,x,y1,x1) 	(abs(y-y1) + abs(x-x1)/3)

	endsearch();
	scr_attr(A_NORMAL);
	for (fp = f;;) switch (c = getfield(fp)) {
	case K_TAB:
	case K_RIGHT:
	case K_RETURN:
		if (++fp >= f+NFIELD)
			fp = f;
		break;
	case K_LEFT:
		if (--fp < f)
			fp = f+NFIELD-1;
		break;
	case K_UP:
		if (fp == f) {
			fp = f+NFIELD-1;
			break;
		}
		for (min = 10000, fj = fp-1; fj >= f; fj--)
			if ((d = dist(fp->y,fp->x,fj->y,fj->x)) < min) {
				min = d;
				ft = fj;
			}
		fp = ft;
		break;
	case K_DOWN:
		if (fp == f+NFIELD-1) {
			fp = f;
			break;
		}
		for (min = 10000, fj = fp+1; fj < f+NFIELD; fj++)
			if ((d = dist(fp->y,fp->x,fj->y,fj->x)) < min) {
				min = d;
				ft = fj;
			}
		fp = ft;
		break;
	case K_INSLINE:		/* Rotate index flag */
		fp->isx = (fp->isx + 1) & 03;
		showindex(fp);
		break;
	default:
		help("");
		return kb_push(c);
	}
}

showfield(i)
{
	register ff = 0;
	field *d = &f[i];

	showindex(d);
	if (*d->ptr != '\0') {
		if (found && i+1 == found) {
			ff++;
			scr_attr(foundattrib);
		}
		mvaddnstr(d->y,d->x,d->ptr,d->sz);
		if (ff)
			scr_attr(A_NORMAL);
	} else
		sfill(d->y,d->x,d->sz,' ');
}

showindex(d)
field	*d;
{
	register w = d->isx;

	/* Display indicator of indexing type for field */
	mvscr_add(d->y,d->x-2, ":*#@" + w,1);
}

/* Allow user to change field d */
getfield(d)
field *d;
{
	return scr_read(d->y,d->x,d->ptr,d->sz,0,A_NORMAL);
	/*
	rtext(d->y,d->x,d->sz,d->ty,d->ptr);
	 */
}

help(s)
char	*s;
{
	scr_attr(A_NORMAL);
	if (!s || !*s)
		mvscr_lclear(HELPY);
	else
		mvaddnstr(HELPY,0,s,COLS);
}

showtext()
{
	register i;

	scr_clear();
	scr_attr(A_HALF);
	for (i=0 ; i < NTEXT ; i++)
		mvaddstr(text[i].y,text[i].x,text[i].s);
}

showrec()
{
	register i;

	scr_attr(A_NORMAL);
	for (i = 0 ; i < NFIELD ; i++)
		showfield(i);
	refresh();
}

/*
 *	Return to default indexing
 */
indexdefault()
{
	register field	*fp;

	for (fp = f ; fp < f + NFIELD ; fp++)
		fp->isx = fp->dfltx;
}
