/*
 *	Area filling algorithm.
 *	Fills a square area of 2**N by 2**N
 *	by dividing it into logarithmically smaller squares.
 *
 *	A non-power of two each way square could be filled by
 *	clipping off the extraneous fills.
 *
 *	$Id: adam7.c,v 1.3 1996/07/12 11:55:45 cjh Exp $
 */
#include	<log2.h>
#include	<adam7.h>

#define	False	0
#define	True	1
#define	pow2(n)	(01 << (n))

void
adam7_start(fs, edge_len)
Adam7State	*fs;
int		edge_len;
{
	fs->szlog2 = log2(edge_len);
	fs->bits = 2*fs->szlog2;
	fs->squares = edge_len*edge_len;
	fs->dx = fs->dy = edge_len;
	fs->phase = 01;
	fs->count = 0;
}

int
adam7_next(fs, xp, yp)
Adam7State	*fs;
int		*xp, *yp;
{
	register int	j, k, x, y;

	/*
	 *	Check that we haven't reached the end.
	 */
	if (fs->count == fs->squares)
		return False;

	/*
	 *	See if we've reached a new phase and
	 *	calculate new rectangle size if so.
	 */
	if (fs->count == fs->phase)
	{
		fs->phase <<= 1;
		if (fs->dx < fs->dy)
			fs->dy >>= 1;
		else
			fs->dx >>= 1;
	}

	/*
	 * Reverse the bits from 'count' putting alternate bits into x and y.
	 */
	for (x = y = j = 0, k = fs->count; j < fs->bits; j += 2)
	{
		x <<= 1;
		x |= (k & 01);
		k >>= 1;

		y <<= 1;
		y |= (k & 01);
		k >>= 1;
	}

	/*
	 *	Return results
	 */
	*xp = x;
	*yp = y;
	fs->count++;
	return True;
}

#ifdef	TEST
main(argc, argv)
int	argc;
char	**argv;
{
	Adam7State	fs;
	int		edge_len;
	int		x, y;

	if (argc < 2 || (edge_len = atoi(argv[1])) <= 0)
		printf("Usage: fill N\n"), exit(1);

	adam7_start(&fs, edge_len);
	while (adam7_next(&fs, &x, &y))
		printf("(%d, %d) to (%d, %d)\n", x, y, x+fs.dx, y+fs.dy);
	exit(0);
}
#endif
