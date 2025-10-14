#include	"wot.h"

int	highlf;

/*
 * Add the string s at (y, x), spacefilling to n columns
 */
mvaddnstr(y, x, s, n)
char	*s;
{
	register l;
	register char *p;

	if (n+x > 80)
		n = 80-x;
	for (p = s; p < s+n && *p; p++)
		;

	mvscr_add(y, x, s, l = p-s);

	if (l < n)
	{
		scr_attr(A_NORMAL);
		sfill(y, x+l, n-l, ' ');   /* Blank rest of field */
	}
}

mvaddstr(y, x, s)
char	*s;
{
	mvscr_add(y, x, s, strlen(s));
}

/*
 *	Fill n positions from (y, x) with the character c.
 */
sfill(y, x, n, c)
char	c;
{
	register i, d;
	char	s[20];

	scr_move(y, x);
	for (i = 0; i < 20; s[i++] = c)
		;

	for (d = 20, i = 0; i < n; i += 20)
	{
		if (i+d > n)
			d = n-i;
		scr_add(s, d);
	}
}

mv_cur(y, x)
{
	scr_move(y, x);
	refresh();
}

refresh()
{
	scr_flush();
}

rtext(y, x, size, type, data)
char	*data;
{
	int	c;
	int	flags = 0;
	char	*cp;

	/* Space pad past a null */
	for (cp = data; cp < data+size; cp++)
		if (*cp == '\0')
			break;
	while (cp < data+size)
		*cp++ = ' ';

	if (type&CLR)
		flags |= SR_DFLT;

	c = scr_read(y, x, data, size, flags, A_NORMAL);

	/* Strip trailing spaces */
	for (cp = data+size-1; cp >= data && *cp <= ' '; *cp-- = '\0')
		;

	return c;
}
