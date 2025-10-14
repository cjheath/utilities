/*
 *	Global definitions and parameters	"unibase.h"
 */

/*
 *	Machine dependencies
 */
#define	BPSO	8		/* Bits per sizeof unit */
#define	BPUS	(sizeof(ushort)*BPSO)
	/*
	 *	If machine doesn't need alignment, undefine this
	 *	(must be pwr of 2)
	 */
/*
#define	ALIGN	2		/* byte boundary for alignment */
/* #include	"var.h"		/* */

#define	strassgn(to,from) (to = from)		/* for smart compilers */
/*
#define	strassgn(to,from) (copy(&to,&from,sizeof(to))) /* for dumb compilers */

/*
 *	Parameters
 */
#define	LOCKING   		1	/* enable locking */
/* #define KLOCKING   		1	/* kernel has locking for files */
#define	NAMSIZ			12	/* Size of most names */

#define	RWMODE		2
#define	CRMODE		0666

/*
 *	Typedefs
 */
typedef	long	link;		/* a file pointer or address */
typedef	char	var;		/* Variable data type */
typedef	unsigned short	ushort;
typedef	char	tiny;		/* Tiny integer */
#ifndef	KLOCKING
typedef char	*lock;		/* file name */
#else
typedef	int	lock;		/* lock file descriptor */
#endif

#ifdef	LOCKING
#ifdef	KLOCKING
#define	freelock(l)
#else
#define	freelock(l)	free(l)
#endif
#endif

/*
 *	Exception handling
 */
#include	<setjmp.h>

extern	jmp_buf	_ex_stk[];	/* The catching stack */
extern	short	_ex_cnt;	/* Stack pointer */
extern	int	errno;

#define	when		switch((setjmp(_ex_stk[_ex_cnt++])))
#define	noexception	case 0
#define	exception	case
#define	others		default
#define	endwhen		raise(0,(char *)0)
#define	class(c,n)	((c<<8)+n)
#define	AGAIN		-1

/*
 *	Predefined exception groups
 */
#define	ERRNO		1
#define	DBERR		3
#include	"dberrs.h"

#ifdef	lint
#define void	__void = (long)
extern	long	__void;
#else
#define void
#endif

long	lseek();
char	*mkfname();		/* Build a file name */
char	*malloc();
unsigned short getmask();	/* Get a bit mask */
