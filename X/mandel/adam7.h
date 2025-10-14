/*
 *	Adam7 state structure for the adam7_start(), adam7_next() routines.
 *
 *	$Id: adam7.h,v 1.3 1996/07/12 11:55:45 cjh Exp $
 */

typedef struct
{
	int	szlog2;			/* N */
	int	bits;			/* 2*N */
	long	squares;		/* 2 ** (N*2) */
	long	count;			/* Counts from 0 to squares-1 */
	long	phase;			/* Phase, from 1 to squares by powers */
	int	dx, dy;			/* Size of rectangle to be filled */
}
	Adam7State;

void	adam7_start( /* Adam7StateP, szlog2 */ );
int	adam7_next( /* Adam7StateP, x_ptr, y_ptr */ );
