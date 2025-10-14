/*
 *	Copy even (odd) pages.
 */
char	buf[512];

main(argc, argv)
char	**argv;
{
	int	line = 0;
	int	page;
	int	odd = 0;	/* Even */

	if (**argv == 'o')
		odd = 1;	/* Odd */

	for (line = 0; gets(buf); line++)
	{
		if (line%66 == 0)
			page++;
		if ((page&01) == odd)
			puts(buf);
	}
}
