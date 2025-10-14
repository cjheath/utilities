/*
 *	Definitions for variable length record files
 */
#include	"unibase.h"

#define VL_NSIZE	12	/* Number of sizes */
/* #define VL_REUSE		   /* REUSE free vlinks */

#define MINSIZ(v)	(v->v_h.v_minsiz)	/* Minimum record size */
#define MAXSIZ(v)	((long)MINSIZ(v)<<VL_NSIZE)	/* and maximum */
#define ATABSIZ 	((1<<VL_NSIZE)/BPUS)
#define VL_MAGIC	(unsigned short)0xe501	/* Magic number */

typedef struct {
	long	v_adr;		/* file address */
	unsigned v_size;	/* record size */
}	vlink;

typedef struct {
	unsigned short	v_magic;	/* Magic number */
	int	v_lfd,v_dfd;		/* file descriptors */
	char	*v_lname,*v_dname;	/* file names */
	short	v_lockd;		/* locked count */
	lock	v_lock; 		/* The lock */
	short	v_hchd; 		/* Header changed */
	struct {
		unsigned short	v_hmagic;	/* File magic number */
		long	v_rcnt; 		/* Number of records */
		unsigned v_minsiz;		/* Click size */
		link	v_dfsize;		/* logical EOF of data file */
		link	v_vlnext;		/* Next eof vlink number */
#ifdef	VL_REUSE
		link	v_vlfree;		/* free list of vlinks */
#endif
	}	v_h;
}
	VFILE;

extern	unsigned short	vl_atab[ATABSIZ];
extern	link		vl_aatab;		/* address of current atab */
extern	VFILE		*vl_vatab;		/* VFILE associated with */
	link		vl_lget();
	unsigned	vl_clicks();
	unsigned	vl_read();
	link		vl_addrec();

#ifdef	HOBBLE		/* If we're hobbled */
#undef	HOBBLE
#define	HOBBLE	100	/* Allow 100 records */
#endif
