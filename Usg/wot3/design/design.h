/*
 *	design.h - wot screen design program header
 */
#include "wot.h"

#define	NDATA	64		/* Limit imposed by WOT */

struct data {
	short	d_y;
	short	d_x;
	char	d_n;	/* Index char */
	short	d_s;
};
extern	struct	data	data[NDATA];
extern	short	ndata;
