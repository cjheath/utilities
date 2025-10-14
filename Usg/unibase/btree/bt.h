#include	"unibase.h"

#define BTBSIZ	512		/* Block size */
#define BT_MXD	6
#define BTKSIZ	20		/* Key size */
#define BT_M	23

#undef	LOCKING			/* Don't do locking */

#define NIL		0
#define BT_MAGIC	0x5e5e
#define BT_MXB		65534		/* Maximum value in a b_ndx */
/* #define DEBUG   1 */
#define BT_LEFT 	0		/* Values for putting in BTREE.b_lr */
#define BT_RIGHT	1

typedef unsigned short	b_ndx;

struct	btreei {		/* btree item */
	var	b_key[BTKSIZ];
	b_ndx	b_child;
};

struct	btreeb {
	short	b_nitems;
	b_ndx	b_ch0;
	struct	btreei	b_i[BT_M];
};

#ifndef BT_M		/* In case it needs to be in btuser.h */
#define BT_M	((BTKSIZ-sizeof(b_ndx)-sizeof(int))/sizeof(struct btreei))
#endif

typedef struct {
	short	b_bmagic;		/* Used in ptr checking */
	int	b_fd;			/* file descriptor */
	short	b_lockd;		/* Locked count */
	lock	b_lock; 		/* The lock itself */
	char	*b_name;		/* index file name */
	int	(*b_compare)(); 	/* Comparison routine */
	short	b_hchd; 		/* header is changed */
	struct	btreeh {		/* Btree header */
		short	b_magic;	    /* Magic number */
		b_ndx	b_root; 	    /* Root block */
		short	b_depth;	    /* Tree depth */
		b_ndx	b_next; 	    /* End of file block */
		b_ndx	b_free; 	    /* free list of allocated blocks */
	}
		b_h;			/* The header */
	/*
	 * Following data is a search stack
	 */
	b_ndx	b_path[BT_MXD]; 	/* path to current node */
	short	b_ptr[BT_MXD];		/* index into node */
	b_ndx	b_sibling[BT_MXD];	/* sibling of child */
	char	b_lr[BT_MXD];		/* left/right sibling flag */
	short	b_level;		/* stack height */
}	BTREE;

b_ndx	bt_alloc();
BTREE	*bt_open(), *bt_creat();
extern	struct	btreeb	*BB;
