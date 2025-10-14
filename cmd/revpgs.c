#include <stdio.h>

extern FILE *tmpfile();
extern long  ftell();

long top_of_page[1000];
int  pagelength = 66;

main(argc, argv)
int argc;
char *argv[];
{
	FILE *tmpfp = tmpfile();
	int page = 0;
	int line = 0;
	long pos;
	long next_page_pos;
	int c;

	/* This is a filter, no arguments are allowed:  */
	if (argc > 2)
	{
		fprintf(stderr, "Usage: %s [nlines] <file\n", argv[0]);
		exit(1);
	}

	if (argc == 2)
		pagelength = atoi(argv[1]);

	/* We are about to read the first char of page 0 */
	top_of_page[0] = ftell(tmpfp);

	/*
	 * Copy stdin to the temp file, marking the position of
	 * the first character of each page.
	 */
	while ((c = getchar()) != EOF)
	{
		putc(c, tmpfp);

		switch (c)
		{
		case '\n':
			line++;
			break;
		case '\f':
			line = pagelength;
			break;
		}

		if (line >= pagelength)
		{
			/*
			 * The next character starts a new page,
			 *  mark it.
			 */
			line = 0;
			page++;
			top_of_page[page] = ftell(tmpfp);
		}
	}
	
	/*
	 * If the final page contained a newline,
	 * extend it to 66 lines
	 *
	 */
		/*
	if (line > 0)
		while (line++ < pagelength) putc('\n', tmpfp);

			OR

		putc('\f', tmpfp);
		 */

	/* Mark EOF position as top of page after the final page */
	top_of_page[page + 1] = ftell(tmpfp);

	/*
	 * Now dump the pages from the temp file in
	 * reverse order.
	 */
	while (page >= 0)
	{
		register int ch;
		char buff[BUFSIZ];
		fseek(tmpfp, top_of_page[page], 0);
		next_page_pos = top_of_page[page + 1];
		for (pos = ftell(tmpfp); pos < next_page_pos; pos++)
		{
			ch = getc(tmpfp);
			putchar(ch);
		}
		page--;
	}

	fclose(tmpfp);
}
