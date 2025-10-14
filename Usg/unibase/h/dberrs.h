/*
 *	Errors from db library
 */
#define	E_NLOCK		class(DBERR,1)	/* File not locked */
#define	E_NMAGIC	class(DBERR,2)	/* File not correct type */
#define	E_BADLNK	class(DBERR,3)	/* Bad file link */
#define	E_BADPTR	class(DBERR,4)	/* Bad structure pointer */
#define	E_CORRUPT	class(DBERR,5)	/* Corrupt file structure */
#define	E_FBIG		class(DBERR,6)	/* File too large */
#define	E_BADARG	class(DBERR,7)	/* Bad function argument */
#define	E_NOTOPEN	class(DBERR,8)	/* Attribute not open */
