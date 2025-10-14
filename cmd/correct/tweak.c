/*
 *	Generate modified words from input words list.
 *	Used as part of identifying false hits.
 */
static char *rcsid = "$Header: tweak.c,v 1.4 87/04/10 12:51:23 cjh Exp $";

#include	<stdio.h>
#include	<string.h>

char	w[80];
long	nin, nout;

main()
{
	while (gets(w))
		tweak();
	fprintf(stderr, "Tweak: %ld words from %ld\n", nout, nin);
}

/*
 *	Tweak the word in 'w', outputting combinations.
 */
tweak()
{
	char		buf[80];
	register char	*wp, *bp;
	register	i, c;
	register	len;

	nin++;

	/*
	 *	Try changing letters.
	 */
	for (wp = w; *wp; wp++)
	{
		if (*wp == '\'')
			continue;	/* Don't change a quote */

		strcpy(buf, w);
		bp = buf+(wp-w);

		for (*bp = 'A'; *bp <= 'Z'; (*bp)++)
			out(buf);
	}

	/*
	 *	Try inserting letters.
	 */
	for (i = 0, len = strlen(w); i <= len; i++)
	{
		/*
		 *	If there's a quote at last or secondlast place,
		 *	don't insert anything after it.
		 */
		if (w[i] == '\'' && i >= len-1)
			break;

		bp = buf+i;
		if (i)
			strcpy(buf, w);
		if (i < len)
			strcpy(bp+1, w+i);
		else
			bp[1] = '\0';

		for (*bp = 'A'; *bp <= 'Z'; (*bp)++)
			out(buf);
	}

	/*
	 *	Try deleting letters
	 */
	for (i = 0; i < len; i++)
	{
		if (w[i] == '\'')
			continue;	/* Don't delete a quote */
		if (i)
			strcpy(buf, w);
		strcpy(buf+i, w+i+1);

		out(buf);
	}

	/*
	 *	Try transposing letters
	 */
	for (i = 1; i < len; i++)
	{
		/*
		 *	Don't transpose a quote unless at end or second last.
		 */
		if (i < len-1 && (w[i] == '\'' || w[i-1] == '\''))
			continue;

		strcpy(buf, w);
		c = buf[i];
		buf[i] = buf[i-1];
		buf[i-1] = c;

		out(buf);
	}
}

out(s)
char	*s;
{
	if (strcmp(s, w))
	{
		nout++;
		puts(s);
	}
}
