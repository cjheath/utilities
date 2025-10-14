/* 
 *	Postcode file utilities; set file names, looking up environment.
 *
 *	Author: Clifford Heath, 1983.
 *	This program is hereby released into the public domain.
 */
#define	EXTERN	extern
#include	"pc.h"

pcsetname()
{
	char    *g, *getenv(), *malloc();

	if (g = getenv("POSTCODE"))
	{
		PCFILE = g;
		PCINDEX = malloc(strlen(g)+3);
		PCNAMEI = malloc(strlen(g)+3);
		strcpy(PCINDEX, g);
		strcpy(PCNAMEI, g);
		strcat(PCINDEX, ".i");
		strcat(PCNAMEI, ".n");
	}
	else
	{
		/*
		 *	Default location.
		 */
		PCFILE = "/usr/local/lib/postcodes";
		PCINDEX = "/usr/local/lib/postcodes.i";
		PCNAMEI = "/usr/local/lib/postcodes.n";
	}
}
