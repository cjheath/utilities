/*
 *	Roman numeral conversion.
 */

char *
roman(n)
int	n;
{
	static	char	r[32];
	register char	*rp = r;

	if (n > 10000 || n < 1)
		return "Out of range!";

	/*
	 *	Do the thousands.
	 */
	while (n >= 900)
	{
		if (n >= 1000)
			*rp++ = 'M', n -= 1000;
		if (n < 1000 && n >= 900)
			*rp++ = 'C', n += 100;
	}

	/*
	 *	Do the five hundreds
	 */
	if (n >= 500)
		*rp++ = 'D', n -= 500;
	else if (n >= 400)
	{
		*rp++ = 'C';
		*rp++ = 'D';
		n -= 400;
	}

	/*
	 *	Do the hundreds.
	 */
	while (n >= 90)
	{
		if (n >= 100)
			*rp++ = 'C', n -= 100;
		if (n < 100 && n >= 90)
			*rp++ = 'X', n += 10;
	}

	/*
	 *	Do the fifties.
	 */
	if (n >= 50)
		*rp++ = 'L', n -= 50;
	else if (n >= 40)
	{
		*rp++ = 'X';
		*rp++ = 'L';
		n -= 40;
	}

	/*
	 *	Do the tens
	 */
	while (n >= 9)
	{
		if (n >= 10)
			*rp++ = 'X', n -= 10;
		if (n < 10 && n >= 9)
			*rp++ = 'I', n++;
	}

	if (n >= 5)
		*rp++ = 'V', n -= 5;
	if (n >= 4)
	{
		*rp++ = 'I';
		*rp++ = 'V';
		n -= 4;
	}

	while (n > 0)
		*rp++ = 'I', n--;

	/* Finish up */
	*rp = '\0';
	return r;
}

#ifdef	TEST
main()
{
	int		i;
	char		buf[80];
	char		*gets();

	while (gets(buf) && (i = atoi(buf)) > 0)
		(void)printf("%s\n", roman(i));
	return 0;
}
#endif
