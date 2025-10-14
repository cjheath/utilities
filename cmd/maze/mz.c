#ifdef README
This little program produces random rectangular mazes suitable for display on
a ASCII character device.  It should be easy to convert it for a bitmap
or vector display if desired.
Invoke as "mz nrows ncols".  The output consists of nrows + 1 lines of
2 * ncols + 1 characters, so "mz 22 39" fits on a standard CRT screen.
For more of a challenge, try "mz 65 65" on 11"x17" printer paper.

There is always exactly one solution.
#endif

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#define oneof(n)    (int)(((long)(n) * rand())/RAND_MAX)
#define BOT     0
#define LEFT    1
#define TOP     2
#define RIGHT   3

typedef struct {
	unsigned	c_group:30;
	unsigned	c_bot:1;
	unsigned	c_left:1;
	unsigned	c_next;
} cell_t;

#define group(cell)         cells[cell].c_group
#define setgroup(cell, g)   (cells[cell].c_group = (g))
#define next(cell)          cells[cell].c_next
#define setnext(cell, g)    (cells[cell].c_next = (g))
#define botwall(cell)       !cells[cell].c_bot
#define leftwall(cell)      !cells[cell].c_left
#define isborder(cell)      (group(cell) == 0)
cell_t  *cells;

#define neighbor(cell, side) ((cell) + nboff[side])
int     nboff[4];

#define loc(r, c)           ((r) * width + (c) + 1)
int     nrows, ncols, width, ncells;

void blast(int cell, int side)
{
	switch (side)
	{
	case BOT:	cells[cell].c_bot = 1; break;
	case LEFT:	cells[cell].c_left = 1; break;
	case TOP:	cells[neighbor(cell, TOP)].c_bot = 1; break;
	case RIGHT:	cells[neighbor(cell, RIGHT)].c_left = 1; break;
	}
}

void init()
{
	register int	r, c, cell;
	register long   t;

	t = time((long *)NULL);
	srand((unsigned)t + (unsigned)(t >> 16) + getpid());

	ncells = nrows * ncols;
	width = ncols + 1;

	cells = (cell_t *)calloc((nrows+2) * width, sizeof(cell_t));
	if (!cells)
	{
		fprintf(stderr, "Not enough memory\n");
		exit(-1);
	}
	cells += width;

	for (c = ncols; --c >= 0;)
	{
		for (r = nrows; --r >= 0;)
		{
			cell = loc(r, c);
			setgroup(cell, cell);
		}
		blast(loc(-1, c), LEFT);
	}
	blast(loc(-1, ncols), BOT);
	blast(loc(-1, ncols), LEFT);
	blast(loc(-1, -1), BOT);

	nboff[BOT]   = width;
	nboff[LEFT]  = -1;
	nboff[TOP]   = -width;
	nboff[RIGHT] = 1;
}

#define isconnected(cell1, cell2) (group(cell1) == group(cell2))

/*
 *	Join 'cell' to its neighbour on 'side' by blasting the wall, then
 *	adding all cells that were joined to it to its neighbour's group.
 */
void join(int cell, int side)
{
	register int	ocell;
	register int	newgroup, oldgroup;

	blast(cell, side);

	/* Add all cells that were grouped with 'cell' to neighbours group */
	oldgroup = group(cell);
	newgroup = group(neighbor(cell, side));
	for (cell = oldgroup; cell; ocell = cell, cell = next(cell))
		setgroup(cell, newgroup);

	setnext(ocell, next(newgroup));
	setnext(newgroup, oldgroup);
}

/*
 *	If cell isn't connected or on the border on the bottom or left sides,
 *	connect it, otherwise return false.
 */
int connect(int cell)
{
	register int	side, nb;

	side = oneof(2);
	if (isborder(nb = neighbor(cell, side)) || isconnected(cell, nb))
	{
		side = 1 - side;
		if (isborder(nb = neighbor(cell, side)) || isconnected(cell,nb))
			return 0;
	}
	join(cell, side);
	return 1;
}

#define	vline(x, y, length, thickness)	hline(x, y, thickness, length)
#define	hline(x, y, length, thickness)	printf("\033*p%dx%dY\033*c%da%db0P", \
						x, y, length, thickness)
#define	min(a, b)	((a) < (b) ? (a) : (b))
#define	max(a, b)	((a) > (b) ? (a) : (b))
#define	vsegs(x, y, n)	vline((x)*unit, (y)*unit, (n)*unit+thick, thick)
#define	hsegs(x, y, n)	hline((x)*unit, (y)*unit, (n)*unit+thick, thick)

void printLJ()
{
	register int	c, r;
	register int	ex;
	register int	cell;
	int		unit;
	int		thick;
#ifdef	TEST
	int		nsegs = 0;
#endif

	/*
	 *	Decide approximate square size,
	 *	then line thickness, then exact square size.
	 */
	unit = min(3000/(nrows+1), 2400/(ncols+1));
	thick = max(unit/10, 1);
	unit = min((3000-thick)/(nrows+1), (2400-thick)/(ncols+1));

	for (r = -1; r < nrows; r++)
	{
		for (c = 0; c <= ncols; c++)
		{
			for (
				ex = r;
				ex < nrows && leftwall(cell = loc(ex, c));
				ex++
			)
				cells[cell].c_left = 1;	/* Remove wall */
			if (ex > r)
			{
				vsegs(c, r, ex-r);
#ifdef	TEST
				nsegs++;
#endif
			}

			if (c == ncols)
				break;

			for (
				ex = c;
				ex < ncols && botwall(cell = loc(r, ex));
				ex++
			)
				cells[cell].c_bot = 1;	/* Remove wall */
			if (ex > c)
			{
				hsegs(c, r+1, ex-c);
#ifdef	TEST
				nsegs++;
#endif
			}
		}
	}
#ifdef	TEST
	fprintf(stderr, "nsegs %d\n", nsegs);
#endif
}

void print()
{
	register int	r, c, cell, ch;

	for (r = -1; r < nrows; putchar('\n'), r++)
	{
		for (c = 0; c <= ncols; c++)
		{
			cell = loc(r, c);
			if (leftwall(cell))
				ch = '|';
			else
			{
				ch = '_';
				if (!botwall(cell)
				 && !botwall(neighbor(cell, LEFT)))
					ch = '.';
			}
			putchar(ch);

			if (c == ncols) break;

			putchar(botwall(cell)? '_' : ' ');
		}
	}
}

int main(int argc, char** argv)
{
	register int	n, ncon;
	void		(*printfunc)() = print;

	if (argc > 1 && argv[1][0] == '-')
	{
		switch (argv[1][1])
		{
		case 'l': case 'L':	printfunc = printLJ; break;
		}
		argv++; argc--;
	}
	ncols = 39;
	nrows = 22;
	if (argc == 2)
		ncols = nrows = atoi(argv[1]);
	else if (argc == 3)
	{
		ncols = atoi(argv[1]);
		nrows = atoi(argv[2]);
	}

	init();

	for (ncon = ncells - 1; --ncon >= 0;)
		for (n = oneof(ncells); ; n = (n+1) % ncells)
			if (connect(loc(n/ncols, n%ncols)))
				break;

	blast(loc(0, oneof(ncols)), TOP);
	blast(loc(nrows-1, oneof(ncols)), BOT);

	printfunc();
}
