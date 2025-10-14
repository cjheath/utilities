/*
 * Maze class - creates a maze of specified size.
 */

#define oneof(n)	(int)(rand()%(n))
#define DOWN		0
#define LEFT		1
#define UP		2
#define RIGHT		3
#define NUMDIR		4	/* four directions */

#define FALSE		0
#define TRUE		1

typedef int		boolean;	// TRUE or FALSE
typedef unsigned char	uchar;
typedef unsigned int	uint;
typedef uint		group_t;

typedef struct {
	uint		c_group:30;	// Group number of this cell
	uint		c_bot:1;	// True if bottom wall removed
	uint		c_left:1;	// True if left wall removed
	uint		c_next;		// List of cells in same group
} cell_t;

#define	HOR_OPEN	0x01
#define	VER_OPEN	0x02

class	MazeC
{
public:
			MazeC(int nrows, int ncols);
			~MazeC();

	int		Rows() const { return nrows; }
	int		Cols() const { return ncols; }
	boolean		botwall(uint cell) const
			{ return !(wall[cell]&HOR_OPEN); }
	boolean		leftwall(uint cell) const
			{ return !(wall[cell]&VER_OPEN); }
	uint		loc(int r, int c) const
			{ return r*width + c + 1; }
	uint		neighbor(uint cell, int side) const
			{ return (long)cell + nb_off[side]; }
	void		blast(uint cell, int side);	// to make entrance
	boolean		walled(uint cell, int side);
	boolean		feature(uint cell, int fnum)
			{ return (wall[cell]&(01<<fnum)) != 0; }
	void		setfeat(uint cell, int fnum, boolean b)
			{ wall[cell] = (wall[cell]&~(01<<fnum)) | (b ? (01<<fnum) : 0); }
	int		newfeat() { return next_feat++; }

	void		printtext(int x = -1, int y = -1);

private:
	cell_t*		cells;		// nrows*ncols cells
	uchar*		wall;
	int		nrows, ncols;	// number of rows and columns
	int		nb_off[NUMDIR];	// Neighbour offsets
	int		width, ncells;
	int		next_feat;

	group_t		group(int cell) const
			{ return cells[cell].c_group; }
	group_t		setgroup(int cell, group_t g)
			{ return cells[cell].c_group = g; }
	uint		next(uint cell) const
			{ return cells[cell].c_next; }
	uint		setnext(uint cell, uint n)
			{ return cells[cell].c_next = n; }
	int		isborder(uint cell) const
			{ return group(cell) == 0; }
	boolean		isconnected(uint cell1, uint cell2) const
			{ return group(cell1) == group(cell2); }
	void		join(uint cell, int side);
	boolean		connect(uint cell);
	void		init();
	void		makemaze();
};
