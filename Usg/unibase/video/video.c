#include	"stdio.h"
#include	"video.h"

int	iscolour = 0;
int	fgcolour,bgcolour;
int	echof;
int	cury, curx, actualx, actualy;	/* Cursor posn */

initscr()
{
	fgcolour = WHITE;
	bgcolour = BLACK;
	erase(BLACK);
	mv_cur(0,0);
	refresh();
}

endwin()
{
	mv_cur(LINES-2,0);
	attrib(BLACK);
	attrib(WHITE+REVERSE);
	refresh();
}

echo()
{
	echof = 1;
}

noecho()
{
	echof = 0;
}

raw()
{	  ; }

getch()
{
	refresh();
	if (echof)
		actualx++;
	return bdos(echof ? 1 : 8) & 0xFF;
}

bell()
{
	putchar('\7');
}

mvaddch(y,x,c)
{
	mv_cur(y,x);
	refresh();
	putchar(c);
	actualx++;
}

void
mvaddstr(y,x,s)
char	*s;
{
	char	*ss = s;

	mv_cur(y,x);
	refresh();
	while (*s)
		s++;
	actualx += s-ss;
	if (s == ss)
		return;
	write(1,ss,s-ss);
}

erase(colour)
{
	int	col = fgcolour;
	attrib(colour);
	attrib(BLACK+REVERSE);
	attrib(fgcolour);
	tputs("\033[;H\033[2J");
	actualy = actualx = -1;
}

sfill(y,x,n,c)
{
	char	l[81], *lp = l, *ep = l+n;

	mv_cur(y,x);
	refresh();
	while (lp < ep)
		*lp++ = c;
	*lp++ = '$';
	actualx += n;
	bdos(9,l);
}

standout()
{
	attrib(BLUE);
}

standend()
{
	attrib(WHITE);
}

attrib(col)
int	col;
{
	if (col & REVERSE)	/* Move fg colour to bg */
		bgcolour = fgcolour & 07;
	fgcolour = col & ~REVERSE;
}

getattrib()
{
	return fgcolour;
}

mv_cur(y,x)
{
	cury = y;
	curx = x;
}

void
refresh()
{
	/* Background and foreground colour codes */
	/*			BLA,BLU,GRE,CYA,RED,MAG,YEL,WHI */
	static	char	bg[] = { 40, 44, 42, 45, 41, 46, 43, 47 };
	static	char	fg[] = { 30, 34, 32, 35, 31, 36, 33, 37 };
	static	char	s[10] = "\33[";
	char	*sp;

	static	int	abg = BLACK, afg = WHITE;	/* Actual colours */

	/* Because I don't know how to turn these off w/o reset */
	if ((fgcolour &(INTENSE|BLINKING)) != (afg &(INTENSE|BLINKING))) {
		set_col(0);
		afg = WHITE;
		abg = BLACK;
	}
	if (bgcolour != abg) {
		if (iscolour) {
			set_col(bg[bgcolour]);
			abg = bgcolour;
		} else if (bgcolour != BLACK);
			set_col(7);		/* Ansi reverse */
	}
	if (fgcolour != afg) {
		if (fgcolour & INTENSE)
			set_col(1);	/* Intense colour */
		if (fgcolour & BLINKING)
			set_col(5);	/* Blinking */
		if (iscolour) { 	/* Set foreground colour */
			if ((fgcolour&07) != (afg&07))
				set_col(fg[fgcolour&07]);
		} else switch(fgcolour&07) {
		case WHITE:
		case BLACK:	break;	/* Assume bgcolour not black */
		default:	set_col(4);	/* Ansi underline */
		}
		afg = fgcolour;
	}

	/* Do we need to move cursor ? */
	if (cury == actualy && curx == actualx)
		return;

	sp = s+2;
	if (++cury > 9)
		*sp++ = cury/10 + '0';
	if (cury)
		*sp++ = cury%10 + '0';
	*sp++ = ';';
	if (++curx > 9)
		*sp++ = curx/10 + '0';
	if (curx)
		*sp++ = curx%10 + '0';
	*sp++ = 'H';
	*sp++ = 0;
	tputs(s);
	actualx = curx;
	actualy = cury;
}

set_col(c)
{
	static	char	s[9] = "\33[";
	char	*sp = s+2;

	if (c > 9)
		*sp++ = c/10 + '0';
	if (c)
		*sp++ = c%10 + '0';
	*sp++ = 'm';
	*sp++ = 0;
	tputs(s);
}

void
tputs(s)
char	*s;
{
	char	*ss = s;

	while (*s)
		s++;
	if (s == ss)
		return;
	*s = '$';
	bdos(9,ss);
	*s = 0;
}
