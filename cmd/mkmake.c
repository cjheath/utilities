/*
 *	A program to generate dependency lists for make
 *
 *	Usage: mkmake *.c >>Makefile
 *
 *	Author: Clifford Heath, Hewlett Packard Australian Software Operation.
 *		(uucp, mail: [hpfcla!]hpausla!cjh, ACSnet: cjh@hpausla.oz)
 */
#include	"rcsid.h"
RCSID("$Header: /Users/cjh/src/dormant/cmd/RCS/mkmake.c,v 1.1 1987/03/18 12:11:36 cjh Exp $")

#include <stdio.h>

char	*file;
FILE	*fin;
char	*prefix = "";

main(argc,argv)
char	**argv;
{
	argc--; argv++;
	while (argc--) {
		if ((fin = fopen(file = *argv++,"r")) == NULL) {
			perror(file);
			continue;
		}
		mkmake();
		fclose(fin);
	}
	exit(0);
}

/*
 *	Process the file open on fin.
 */
mkmake()
{
	char		in[200], out[200];
	register char	*cp, *ep, *op = out;
	register	stop, col;
	register	must;

	for (cp = file; *cp != '\0'; cp++)
		;
	if (cp > file)
		cp[-1] = 'o';
	must = 1;

	stop = (cp-file+1)/8;
	if (stop < 2)
		col = 16;
	else
		col = cp-file+2;

	while (fgets(in,sizeof(in),fin) != NULL)
	{
		/* Look only at include lines */

		if (in[0] != '#')
			continue;

		for (cp = in+1; *cp == ' ' || *cp == '\t'; cp++)
			;

		if (strncmp(cp, "include", 7) != 0)
			continue;

		/* find start of file name */

		for (cp += 7; *cp != '\n' && *cp != '\0'; cp++)
			if (*cp == '"' || *cp == '<' )
				break;

		if (*cp != '"' )
			continue;

		/* find end of file name */

		for (ep = ++cp; *ep != '\n' && *ep != '\0' && *ep != '"'; ep++)
			;
		*ep = '\0';

		/* Is it an ignored file ? */

		if (strcmp(cp,"refer") == 0
		 || strcmp(cp,"define") == 0)
			continue;

		/* try to find the header file */

		findinclude(cp);

		/* Time to flush line ? */

		if (col + (ep-cp)+strlen(prefix)+2 > 79) {
			/* Must we now print the file name ? */
			if (must) {
				name(stop);
				must = 0;
			}
			printf("%.*s\\\n\t\t", op-out, out);
			col = 16;
			op = out;
		}
		while (*op++ = *prefix++)
			col++;
		op--;
		while (cp < ep)
		{
			*op++ = *cp++;
			col++;
		}
		*op++ = ' ';
		col++;
	}
	if (op > out && op[-1] == ' ')
		op--;
	if (op > out) {
		if (must)
			name(stop);
		printf("%.*s\n\n", op-out, out);
	}
}

name(stop)
{
	printf("%s:",file);
	if (stop < 2)
		while (stop < 2)
		{
			printf("\t");
			stop++;
		}
	else
		printf(" ");
}

/*
 *	Try to find the include file, so we can set the prefix to
 *	something sensible.
 */
findinclude(hdr)
char	*hdr;
{
	register char	*cp;
	char		buf[200];
	char		*strrchr();

	prefix = 0;
	/* Look in same directory as file */
	strcpy(buf,file);
	if ((cp = strrchr(buf,'/')) == NULL)
		cp = buf;
	else
		cp++;
	strcpy(cp,hdr);
	if (access(buf,0) == 0)		/* Is in same directory */
		prefix = "";
	/*
	 *	Try other paths
	 *
	 *	Not implemented.
	 *	Should take -I options like cc,
	 *	with prefix given as in "mkmake '-I../h=$H/'  *.c"
	 */

	if (prefix == 0)
		prefix = "$H/";
}
