/*
 *	WOT header file
 */
#include	"unibase.h"
#include	"bt.h"
#include	<ctype.h>
#include	<signal.h>
#include	"vbl.h"
#include	"display.h"
#define		Tolower(c)	(isupper(c)?tolower(c):c)

#define	VLINCR	20

#define SEARCHSIZ	30		/* size of search string */
#define FINDY		21		/* y coord of find string */
#define FINDX		14		/* x coord of find string */
#define	HELPY		20

struct	text {
	int	y,x;
	char	*s;
};

#ifdef	LOADSCR
struct	ltext {
	int	y,x;
	short	so;
};
#endif

typedef struct {
	int	y,x;
	int	sz,ty;			/* size, type, offset */
	char	*ptr;			/* Location */
	char	*sel;			/* Selection data */
	char	wasx;			/* Previous indexing type */
	char	isx;			/* Current indexing type */
	char	dfltx;			/* Default indexing type */
}
	field;

#define	BTDATSIZ	(BTKSIZ-sizeof(link)-sizeof(short))

struct	btreei {
	link	b_link;
	short	b_type;
	char	b_key[BTDATSIZ];
};

/* Data checking types */
#define PRINT		1
#define ALPHA		2
#define NUMRC		3
#define	CLR		0x100

/* Indexing types */
#define	TNONE		00		/* Not indexed */
#define	TSIMPLE		01		/* Simple indexing */
#define	TWORD		02		/* Word indexing */
#define	TPHON		03		/* Phonetic indexing */

#define	MINWORD		4		/* Shortest word for word indexing */

/* Modes */
#define	FIND		1
#define	SELECT		2

BTREE	*bt_open(), *bt_creat();
char	*word();
char	*soundex();
extern	BTREE	*b;			/* The btree descriptor */
extern	VFILE	*datav;	 		/* Data file descriptor */
extern	char	*arg;			/* Argv[1] */
extern	link	recno;			/* Current record address or -1 */
extern	char	*rec;			/* The fixed-length data area */
extern	char	*vrec;			/* The variable data area */
extern	int	haverec;
extern	int	NFIELD; 		/* Number of fields */
extern	int	NTEXT;			/* Number of text entries */
extern	unsigned RECSIZ; 		/* obvious ! */
extern	field	*f;			/* field descriptors */
extern	struct	text	*text;		/* Screen fixed text */
extern	int	found;			/* field no +1 found on */
extern	int	mode;			/* Search mode */
extern	char	srchstr[];		/* Search string for find and next */
extern	int	srching;		/* "find" state */
extern	char	*reason;		/* The reason something failed */
extern	char	startcom;		/* Initial command to execute */
extern	char	*dbname;		/* Name of database */
extern	char	wbuf[];			/* buffer used by word() */

char	*calloc(), *getenv();

#define	VRECSIZ	RECSIZ+NFIELD+1		/* Allow room for index list */

/* Values to return from match and smatch */
#define MATCH		0		/* Must be zero */
#define MATCHHI 	1
#define MATCHLO 	(-1)
#define MATCHBAD	2		/* Reserved for regex matching */
