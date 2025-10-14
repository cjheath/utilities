/*
 *	Knights puzzle
 */
#include	<stdio.h>
#include	<stdlib.h>

#ifndef	ORDER
#define	ORDER	4
#endif
#define	MAX	(ORDER*ORDER)
#define	ROW	(ORDER+4)
#define	FIRST	(ROW*2+2)
#define	TRIANGLE(m)	(((m)*((m)-1))/2)

int	board[ROW*ROW];
int	nextmove[ROW*ROW];
int	trace[MAX+1];

int	moves[8] =
{
		-2*ROW-1,	-2*ROW+1,
	-ROW-2,				-ROW+2,
	 ROW-2,				ROW+2,
		2*ROW-1,	2*ROW+1,
};

void	init_board();
int	solve(int);
void	print_solution();

main()
{
	int	solutions;
	int	x, y;

	init_board();

	/*
	 * The possible start positions are limited to the upper triangle
	 * of the top left quarter, all the rest are reflections or rotations
	 */
	for (y = 0; y < (ORDER+1)/2; y++)
	{
		for (x = y; x < (ORDER+1)/2; x++)
		{
			solutions = solve(FIRST+x+y*ROW);

			if (solutions)
				printf("%d", solutions);
			else
				printf("No", solutions);
			printf(" solutions found from (%d, %d)\n", x+1, y+1);
		}
	}

	exit(0);
}

/*
 *	Initialise the perimeter fences around the board
 */
void
init_board()
{
	int	pos = 0;

	/* Top fence */
	while (pos < ROW*2)
		board[pos++] = -1;

	while (pos < ROW*(2+ORDER))
	{
		board[pos] = -1;		/* Left fence */
		board[pos+1] = -1;
		board[pos+2+ORDER] = -1;	/* Right fence */
		board[pos+2+ORDER+1] = -1;
		pos += ROW;
	}

	/* Bottom fence */
	while (pos < ROW*ROW)
		board[pos++] = -1;
}

/*
 *	Solve the knights puzzle starting from the square "start".
 */
int
solve(int start)
{
	int	solutions = 0;
	int	pos;
	int	nextpos;
	int	move = 1;

	pos = start;
	move = 1;		/* First mark we'll use */
	board[pos] = move;	/* Mark the starting move */
	for (;;)
	{
		if (nextmove[pos] < 8)
		{
			/* We haven't tried all 8 moves, try to another */
			nextpos = pos + moves[nextmove[pos]++];
			if (board[nextpos])
				continue;  /* Space not vacant, can't move */

			/* Move forward */
			trace[move] = pos;	/* remember where from*/
			board[nextpos] = ++move;/* Mark new move */
			pos = nextpos;		/* we've moved */
		/*
			printf(
				"move %d in (%d, %d)\n",
				move,
				(pos-2)%ROW,
				pos/ROW-2
			);
		*/
		}
		else
		{	/* Back up, no more moves from here */
			if (move == MAX)
			{	/* Backing up from a solution, print it */
				solutions++;
				print_solution(); 
			}
			board[pos] = 0;	/* Unmark the move */
			nextmove[pos] = 0; /* clean up for reuse */
			if (--move < 1)
				break;	/* Catch program completion */
			pos = trace[move];
		/*
			printf(
				"Backup from move %d to (%d, %d)\n",
				move+1,
				(pos-2)%ROW,
				pos/ROW-2
			);
		*/
		}
	}
	return solutions;
}

void
print_solution()
{
	int	x, y;

	for (y = FIRST; y < FIRST+ORDER*ROW; y += ROW)
	{
		for (x = 0; x < ORDER; x++)
			printf("%2d ", board[y+x]);
		printf("\n");
	}
	printf("\n");
}
