#include	"vbl.h"
#include	"bt.h"
/*
 *	Transaction processor header
 *
 *	Relation structures etc defined here
 */
#define	RECMAG	0xe329		/* Record structure magic number */
#define	MAXRSIZ	4096		/* 4k record size */
#define	TPHEADER (link)0
#define	TPATTR	(link)1

/*
 *	An attribute
 */
typedef	struct {
	char	a_name[NAMSIZ];
	tiny	a_flag;
	tiny	a_domain;
	tiny	a_msize;	/* Maximum size */
	short	a_offs;		/* Offset into record */
	short	a_key;		/* Offset into key data */
}
	Attrib;
#define	TPREAD		0x1	/* Reading this attr allowed */
#define	TPWRITE		0x2	/* Writing this attr allowed */
#define	TPINDEX		0x4	/* Attribute is indexed */

/*
 *	Relation
 */
typedef	struct relation {
	struct	relation	*r_next;
	char	*r_name;	/* Relation name */
	short	r_open;		/* open count */
	short	r_type;		/* Primary access method used */
	union {
		VFILE	*r_vfile;
	}	r_file;
	ushort	r_rmax;		/* Maximum or absolute record size */
	ushort	r_kmax;		/* Maximum key info */
	ushort	r_nattr;	/* No of attributes */
	Attrib	*r_attr;	/* The attributes */
	ushort	r_nindex;	/* Number of indexed fields */
	BTREE	*r_bt;		/* The index */
}
	Relation;

/*
 *	Record structure
 */
typedef	struct {
	short	rec_magic;
	Relation	*rec_r;
	link	rec_link;		/* The current record link */
	short	rec_changes;		/* Record has been changed */
	var	*rec_data;		/* The data */
	tiny	*rec_fsize;		/* Actual field sizes */
	var	*rec_key;		/* The original key data */
	tiny	*rec_ksize;		/* Original key size */
}
	Record;

/*
 *	Key structure for btrees
 *	sizeof(Key) == BTKSIZ == 20 bytes.
 */
#define	TPKDSIZ	12
typedef struct {
	var	k_data[TPKDSIZ];	/* The data */
	link	k_link;			/* Link to the appropriate record */
	short	k_attr;			/* The attribute number */
	tiny	k_domain;		/* The domain of the attrib (for cmp) */
	tiny	k_spare;
}
	Key;

#define	TPUNIQUE	0x80		/* Things for k_domain */
#define	TPREVERSE	0x40
#define	TPSTRING	0x00	/* Basic types */
#define	TPLONG		0x01

EXTERN	Relation	*open_rel;
EXTERN	var		tp_rbuf[MAXRSIZ];

int	tp_btcmp();
#define	tp_chp(mag,ptr)	if (ptr->rec_magic != mag)\
				raise(E_BADPTR,__FILE__);

Record	*tp_open(), *tp_make();
