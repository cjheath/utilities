/*
 *	Shrink dictionary by removing extra /'s
 */
static char *rcsid = "$Header: shrink.c,v 1.1 87/04/06 16:09:55 cjh Exp $";

char	buf[80];

main()
{
	register char	*cp;

	while (gets(buf))
	{
		if (cp = strchr(buf, '/'))
			while (cp = strchr(cp+1, '/'))
				strcpy(cp, cp+1);	/* Zap extra / */
		puts(buf);
	}
}
