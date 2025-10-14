/*
 *	Maze generation program
 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

typedef	short		wall;

#define	wallof(x, y)	((y)*width + (x))
#define	floorof(x, y)	(~((y)*width + (x)))

#define	min(a, b)	((a) < (b) ? (a) : (b))
#define	max(a, b)	((a) > (b) ? (a) : (b))

/*
 *	Maze data structures
 */
int	width, height;
char	*rooms;
#define	roomat(x, y)	rooms[(y)*width + (x)]
#define	NO_FLOOR		0x80
#define	NO_WALL			0x40
#define	REACHABLE		0x3F	/* Remaining bits in byte */
wall	*rw;			/* Reachable walls */
				/* floor numbers are complemented hence -ve */
				/* walls are from 0 .. w*h */
int	nrw;			/* Number of reachable walls */

#ifdef	TEST
int	max_nrw;
#endif

int reachroom(wall r, int from);
void breakwall(wall w);
void canreach(int x, int y, wall w);
void printHP(int x, int y);
void printmazeLJ();

void maze(int wi, int he)
{
	register int	w;

#ifdef	DEBUG
	srand(0);
#else
	srand(time((long*)0));
#endif

	/*
	 *	Initialise the maze
	 */
	width = wi;
	height = he;
	rooms = calloc(wi*he, sizeof(char));
	rw = (wall*)calloc(wi*he/2, sizeof(wall));
	nrw = 0;
#ifdef	TEST
	max_nrw = 0;
#endif
	roomat(width-1, height-1) |= NO_WALL;		/* Exit */

	/* reachroom(0, 1);			* Start at top left */
	/* reachroom(width*height-1, 2);   	* Start at bottom right */
	reachroom(rand() % (width*height), 1);	/* Start somewhere */

	/*
	 *	Make the maze
	 */
	while (nrw > 0)
	{
		breakwall(rw[w = rand() % nrw]);

		/* Delete this wall from those to be broken */
		for (; w < nrw-1; w++)
			rw[w] = rw[w+1];
		nrw--;
	}
}

void breakwall(wall w)
{
	int	domain;
	int	newroom;

	if (w >= 0)
	{		/* Break a wall */
		
		if ((domain = rooms[w] & REACHABLE) != 0)
			newroom = w+1;	/* Break in from left */
		else
		{			/* Break in from right */
			domain = rooms[w+1] & REACHABLE;
			newroom = w;
		}
		if (reachroom(newroom, domain))
			rooms[w] |= NO_WALL;
	}
	else
	{		/* Break through floor */
		/* ~w is the room number of which w is the floor */
		/* so ~w+width is the room number of the room below */

		if ((domain = rooms[~w] & REACHABLE) != 0) /* Top room is reachable */
			newroom = ~w+width;	/* so new room is below */
		else
		{				/* new room is above */
			domain = rooms[~w+width] & REACHABLE;
			newroom = ~w;
		}
		if (reachroom(newroom, domain))
			rooms[~w] |= NO_FLOOR;
	}
}

int reachroom(
	wall r,		/* Room number we've reached */
	int from	/* What domain we've reached it from */
)
{
	register int	x, y;

	if (rooms[r] & REACHABLE)
		return 0;	/* Already was reached by another wall */
	rooms[r] |= from;	/* Set the domain from which REACHABLE */
	x = r%width;
	y = r/width;
	if (x > 0)
		canreach(x-1, y, wallof(x-1, y));
	if (y > 0)
		canreach(x, y-1, floorof(x, y-1));
	if (x < width-1)
		canreach(x+1, y, wallof(x, y));
	if (y < height-1)
		canreach(x, y+1, floorof(x, y));
#ifdef	TEST
	if (nrw > max_nrw)
		max_nrw = nrw;
#endif
	return 1;
}

/*
 *	If we were to break wall w, we could reach room (x, y).
 */
void canreach(int x, int y, wall w)
{
	if ((roomat(x, y) & REACHABLE) == 0)
		rw[nrw++] = w;
}

/*
 *	print it out
 */
void printmaze()
{
	register int	x, y;
	register char*	rp;

	for (x = 0; x < width; x++)
		printf("__");
	printf("\n");

	for (rp = rooms, y = 0; y < height; y++)
	{
		if (y == 0)
			printf(" ");
		else
			printf("|");

		for (x = 0; x < width; x++, rp++)
			printf(
				"%c%c",
				*rp & NO_FLOOR ? ' ' : '_',
				*rp & NO_WALL ? '_' : '|'
			);
		printf("\n");
	}
}

/*
 *	print it out
 */
void printmazeHP()
{
	register int	x, y;

	for (y = -1; y < height; y++)
	{
		printf("\016");		/* ^N */
		for (x = -1; x < width; x++)
			printHP(x, y);
		printf("\n");
	}
}

void printHP(int x, int y)
{
	register int	index = 0;
	char*	rp = &roomat(x, y);
	char*	rrp = rp+1;
	char*	drp = rp+width;
#define	TOP	0x1
#define	BOTTOM	0x2
#define	LEFT	0x4
#define	RIGHT	0x8

	if (y >= 0)				/* Not top edge */
	{
		if (x < 0)
		{
			if (y > 0)			/* Except entrance... */
				index |= TOP;		/* do left edge */
		}
		else
			index |= (*rp & NO_WALL) ? 0 : TOP;
	}

	if (x < 0)
	{
		if (y > 0)				/* Except entrance... */
			index |= BOTTOM;		/* do left edge */
	}
	else
		index |= (*drp & NO_WALL) ? 0 : BOTTOM;

	if (y < 0)
		index |= RIGHT;			/* Top edge */
	else
		index |= (*rrp & NO_FLOOR) ? 0 : RIGHT;

	if (x >= 0)				/* Not left edge */
	{
		if (y < 0)
			index |= LEFT;		/* Top edge */
		else
			index |= (*rp & NO_FLOOR) ? 0 : LEFT;
	}
	printf("%c", " :::;sw2;aq1;430"[index]);
}

void printmazeLJ()
{
	register int	x, y;
	register char*	rp;
	int		unit = min(3000/height, 2400/width);
	int		thick = max(unit/10, 1);

#define	vline(x, y, length, thickness)	hline(x, y, thickness, length)
#define	hline(x, y, length, thickness)	printf("\033*p%dx%dY\033*c%da%db0P", \
						x, y, length, thickness)

	unit = min((3000-thick)/height, (2400-thick)/width);

	hline(0, 0, width*unit, thick);			/* Top line */
	hline(0, height*unit, width*unit, thick);	/* Bottom line */
	vline(0, unit, (height-1)*unit, thick);		/* Left line */
	vline(width*unit, 0, (height-1)*unit, thick);	/* Right line */

	for (rp = rooms, y = 0; y < height; y++)
	{
		for (x = 0; x < width; x++, rp++)
		{
			if ((*rp & NO_FLOOR) == 0)
				hline(x*unit, (y+1)*unit, unit+thick, thick);
			if ((*rp & NO_WALL) == 0)
				vline((x+1)*unit, y*unit, unit+thick, thick);
		}
	}
}

int main(int argc, char** argv)
{
	int	w = 39, h = 22;
	void	(*printfunc)() = printmaze;

	if (argc > 1 && argv[1][0] == '-')
	{
		switch (argv[1][1])
		{
		case 'h': case 'H':	printfunc = printmazeHP; break;
		case 'l': case 'L':	printfunc = printmazeLJ; break;
		}
		argv++; argc--;
	}
	if (argc == 2)
		w = h = atoi(argv[1]);
	else if (argc == 3)
	{
		w = atoi(argv[1]);
		h = atoi(argv[2]);
	}

	maze(w, h);
	printfunc();
#ifdef	TEST
	printf("max_nrw = %d\n", max_nrw);
#endif
	return 0;
}
