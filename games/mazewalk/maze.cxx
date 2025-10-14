/*
 * Maze class - creates a maze of specified size.
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <limits.h>

#include "maze.hxx"

void
MazeC::blast(uint cell, int side)
{
	switch (side)
	{
	case DOWN:	wall[cell] |= HOR_OPEN; break;
	case LEFT:	wall[cell] |= VER_OPEN; break;
	case UP:	cell = neighbor(cell, UP);
			wall[cell] |= HOR_OPEN;
			break;
	case RIGHT:	cell = neighbor(cell, RIGHT);
			wall[cell] |= VER_OPEN;
			break;
	}
}

boolean
MazeC::walled(uint cell, int side)
{
	uint		r;

	switch (side)
	{
	case DOWN:	r = wall[cell]&HOR_OPEN; break;
	case LEFT:	r = wall[cell]&VER_OPEN; break;
	case UP:	cell = neighbor(cell, UP);
			r = wall[cell]&HOR_OPEN;
			break;
	case RIGHT:	cell = neighbor(cell, RIGHT);
			r = wall[cell]&VER_OPEN; break;
	}
	// printf("walled(%d, %d) is %d\n", cell, side, !(r&OPEN));
	return !r;
}

/*
 *	Join 'cell' to its neighbour on 'side' by blasting the wall, then
 *	adding all cells that were joined to it to its neighbour's group.
 */
void
MazeC::join(uint cell, int side)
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
boolean
MazeC::connect(uint cell)
{
	register int	side, nb;

	side = oneof(2);
	if (isborder(nb = neighbor(cell, side)) || isconnected(cell, nb))
	{
		side = 1 - side;
		if (isborder(nb = neighbor(cell, side)) || isconnected(cell,nb))
			return FALSE;
	}
	join(cell, side);
	return TRUE;
}

void
MazeC::init()
{
	register int	r, c, cell;
	register long	t;
	// extern	 long	time();
	// extern	 char	*calloc();

	t = time((long *)NULL);
	srand((unsigned)t + (unsigned)(t >> 16) + getpid());

	ncells = nrows * ncols;
	width = ncols + 1;

	wall = (uchar*)calloc((nrows+2) * width, 1);
	if (!wall)
	{
		fprintf(stderr, "Not enough memory\n");
		exit(-1);
	}
	wall += width;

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
	blast(loc(-1, ncols), DOWN);
	blast(loc(-1, ncols), LEFT);
	blast(loc(-1, -1), DOWN);

	nb_off[DOWN]   = width;
	nb_off[LEFT]  = -1;
	nb_off[UP]   = -width;
	nb_off[RIGHT] = 1;
}

void
MazeC::makemaze()
{
	long	ncon;
	uint	n;

	for (ncon = ncells - 1; --ncon >= 0;)
		for (n = oneof(ncells); ; n = (n+1) % ncells)
			if (connect(loc(n/ncols, n%ncols)))
				break;
}

MazeC::MazeC(int a_nrows, int a_ncols)
: nrows(a_nrows)
, ncols(a_ncols)
, next_feat(2)
{
	init();
	makemaze();
}

MazeC::~MazeC()
{
	cells -= width;
	free(cells);
}

void
MazeC::printtext(int x, int y)
{
	register int	r, c, cell, ch;

	putchar(' ');
	for (c = 0; c < Cols(); c++)
	{
		putchar(' ');
		putchar('0'+c%10);
	}
	putchar('\n');

	for (r = -1; r < Rows(); putchar('\n'), r++)
	{
		putchar('0'+r%10);
		for (c = 0; c <= Cols(); c++)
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

			if (c == Cols()) break;

			ch = ' ';
			if (botwall(cell))
				ch = '_';
			if (c == x && r == y)
				ch = '+';
			putchar(ch);
		}
	}
}
