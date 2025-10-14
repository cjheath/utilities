/*
 * Maze test program - creates a maze and prints it in laserjet or text mode
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <limits.h>

#include "maze.hxx"

#if 0
printLJ(MazeC* m)
{
#define vline(x, y, length, thickness)	hline(x, y, thickness, length)
#define hline(x, y, length, thickness)	printf("\033*p%dx%dY\033*c%da%db0P", \
						x, y, length, thickness)
#define min(a, b)	((a) < (b) ? (a) : (b))
#define max(a, b)	((a) > (b) ? (a) : (b))
#define vsegs(x, y, n)	vline((x)*unit, (y)*unit, (n)*unit+thick, thick)
#define hsegs(x, y, n)	hline((x)*unit, (y)*unit, (n)*unit+thick, thick)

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
	unit = min(3000/(m->Rows()+1), 2400/(m->Cols()+1));
	thick = max(unit/10, 1);
	unit = min((3000-thick)/(m->Rows()+1), (2400-thick)/(m->Cols()+1));

	for (r = -1; r < m->Rows(); r++)
	{
		for (c = 0; c <= m->Cols(); c++)
		{
			for (
				ex = r;
				ex < m->Rows() && m->leftwall(cell = m->loc(ex, c));
				ex++
			)
				cells[cell].c_left = 1; /* Remove wall */
			if (ex > r)
			{
				vsegs(c, r, ex-r);
#ifdef	TEST
				nsegs++;
#endif
			}

			if (c == m->Cols())
				break;

			for (
				ex = c;
				ex < m->Cols() && m->botwall(cell = m->loc(r, ex));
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
#endif

print(MazeC* m)
{
	register int	r, c, cell, ch;

	for (r = -1; r < m->Rows(); putchar('\n'), r++)
	{
		for (c = 0; c <= m->Cols(); c++)
		{
			cell = m->loc(r, c);
			if (m->leftwall(cell))
				ch = '|';
			else
			{
				ch = '_';
				if (!m->botwall(cell)
				 && !m->botwall(m->neighbor(cell, LEFT)))
					ch = '.';
			}
			putchar(ch);

			if (c == m->Cols()) break;

			putchar(m->botwall(cell)? '_' : ' ');
		}
	}
}

main(int argc, char **argv)
{
	MazeC*		maze;
	int		ncols, nrows;
	int		(*printfunc)(MazeC*) = print;

	if (argc > 1 && argv[1][0] == '-')
	{
		switch (argv[1][1])
		{
#if 0
		case 'l': case 'L':	printfunc = printLJ; break;
#endif
		default:
			break;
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

	maze = new MazeC(nrows, ncols);

	maze->blast(maze->loc(0, oneof(ncols)), UP);
	maze->blast(maze->loc(nrows-1, oneof(ncols)), DOWN);

	maze->printtext();

	exit(EXIT_SUCCESS);
}
