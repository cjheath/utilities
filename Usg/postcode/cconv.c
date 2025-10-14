/* 
 *	Do case conversion for postcode file database.
 *	stdin should be lines with 4 bytes of postcode, followed by placename
 *	in uppercase. The placename is converted to lower case, except for 1st
 *	letter of each word and letters following apostrophes.
 */
#include	<stdio.h>
#include	<ctype.h>

char    line[80];

#define	FALSE	0
#define	TRUE	1

main()
{
	register char   *p;
	register        first;

	while (gets(line) == line)
	{
		printf("%.4s\t", line);
		p = line+4;
		first = TRUE;
		while (*p)
		{
			if (isupper(*p))
			{
				if (!first)
					*p = tolower(*p);
				first = FALSE;
			}
			else
				first = (*p != '\'');
			p++;
		}
		printf("%s\n", line+4);
	}
	exit(1);
}
