/*
 *	Hash functions, table lookup and update.
 */
static char *rcsid1 = "$Header: hash.c,v 1.4 87/11/05 11:31:47 cjh Exp $";

#ifndef	NHASH
#define	NHASH	17
#endif

good(word)
register char	*word;
{
	register	i;
	unsigned long	hbit;

	for (i = 0, hash(word); i < NHASH; i++, nexthash())
	{
		hbit = (hval>>5) % size;
		if ((htab[hbit/8] & (01 << (hbit%8))) == 0)
			return 0;
	}
	return 1;
}

add(word)
register char	*word;
{
	register	i;
	unsigned long	hbit;

	added = 1;
	for (i = 0, hash(word); i < NHASH; i++, nexthash())
	{
		hbit = (hval>>5) % size;
		htab[hbit/8] |= 01 << (hbit%8);
	}
}

hash(word)
register char	*word;
{
	register unsigned long c;

	for (hval = 0; *word; word++)
	{
		if (*word >= 'a' && *word <= 'z')
			c = *word-'a'+1;
		else if (*word >= 'A' && *word <= 'Z')
			c = *word-'A'+1;
		else if (*word == '\'')
			c = 27;
		else if (*word == '-')
			c = 28;
		else
			continue;

		/*
		 *	24391 is first prime after 29^2,
		 *	20511157 is first prime after 29^4
		 */
		hval ^= c+c*24391+c*20511157;
		/*
		hval ^= c+c*19683+c*387420489;
		 */

		hval = hval*1103515245L + 12345;
	}
}

nexthash()
{
	hval = hval*1103515245L + 12345;
}
