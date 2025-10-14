#include	"wot.h"

main()
{
	loadscr("");
	wrtscr("screen.def");
	exit(0);
}

/*
 *	Screen definitions
 */

static	struct text _text[] = {
/*	Y,X,	String	*/
#ifndef	USA
	0,0,	"Surname",
#else
	0,0,	"Last name",
#endif
	0,49,	"Phone number",
	1,0,	"Other names",
	1,52,	"Business",
	2,51,	"Extension",
#ifndef	USA
	3,0,	"Home Address",
#else
	3,0,	"Residence",
#endif
	3,56,	"Home",
	5,0,	"Suburb",
	6,0,	"State",
#ifndef	USA
	6,52,	"Postcode",
#else
	6,52,	"Zip code",
#endif
	8,0,	"Company",
	8,55,	"Phone",
	9,0,	"Department",
	9,55,	"Telex",
	11,0,	"Address",
	13,0,	"Suburb",
	14,0,	"State",
#ifndef	USA
	14,52,	"Postcode",
#else
	14,52,	"Zip code",
#endif
	16,0,	"Comments",
#ifndef unix
	24,59,	"(c)Copyright 1983 USG",
#else
	21,66,	"(c) Copyright",
	22,66,	"1984, U.S.G.",
	23,66,	"Products",
#endif

-1,0,	0
};
struct	text	*text = _text;

static	field _f[] = {
/*	Y,X,	Siz,Typ, 0,0,0,0,	Ndx */
	0,15,	20,PRINT,0,0,0,0,	TSIMPLE,	/* Surname */
	1,15,	30,PRINT,0,0,0,0,	TSIMPLE,	/* Othernames */

	1,63,	12,NUMRC,0,0,0,0,	0,		/* Business phone */
	2,63,	6, NUMRC,0,0,0,0,	0,		/* Extension */
	3,63,	12,NUMRC,0,0,0,0,	0,		/* Home phone */

	3,15,	30,PRINT,0,0,0,0,	0,		/* Address 1 */
	4,15,	30,PRINT,0,0,0,0,	0,
	5,15,	20,PRINT,0,0,0,0,	TSIMPLE,	/* Suburb */
	6,15,	20,PRINT,0,0,0,0,	0,		/* State */
	6,63,	8, NUMRC,0,0,0,0,	0,		/* Postcode */

	8,15,	30,PRINT,0,0,0,0,	TSIMPLE,	/* Company */
	9,15,	30,PRINT,0,0,0,0,	0,		/* Department */
	8,63,	12,NUMRC,0,0,0,0,	0,		/* Co. Phone */
	9,63,	12,NUMRC,0,0,0,0,	0,		/* Telex */

	11,15,	30,PRINT,0,0,0,0,	0,		/* Address 1 */
	12,15,	30,PRINT,0,0,0,0,	0,
	13,15,	20,PRINT,0,0,0,0,	TSIMPLE,	/* Suburb */
	14,15,	20,PRINT,0,0,0,0,	0,		/* State */
	14,63,	8, NUMRC,0,0,0,0,	0,		/* Postcode */

	16,15,	64,PRINT,0,0,0,0,	TSIMPLE,	/* Comments 1 */
	17,15,	64,PRINT,0,0,0,0,	0,		/* Comments 2 */
	18,15,	64,PRINT,0,0,0,0,	0,		/* Comments 3 */

	-1,0,	0,0,0,0,	0
};
field	*f = _f;
unsigned short RECSIZ;		/* Total size of data */
int	NTEXT,NFIELD;		/* Number of these things */

/* ARGSUSED */
loadscr(p)
char	*p;
{
	register i;
	unsigned short s;

	for (i = 0; text[i].y >= 0; i++)
		;
	NTEXT = i;
	/*
	 *	Setup field structures
	 */
	s = 0;
	for (i = 0; f[i].y >= 0; i++)
		s += f[i].sz + 1;	/* Accumulate data size */
	RECSIZ = s;
	NFIELD = i;
}
