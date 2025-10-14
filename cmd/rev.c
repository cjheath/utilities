#include	<stdlib.h>
#include	<string.h>
#include	<stdio.h>

void
rev(const char* filename)
{
	char	buf[16385];
	FILE*	fp = strcmp("-", filename) == 0
			? stdin
			: fopen(filename, "r");
	if (!fp)
	{
		perror(filename);
		exit(EXIT_FAILURE);
	}
	while (fgets(buf, sizeof(buf), fp))
	{
		const char*	cp = buf+strlen(buf);
		int		newline = 0;
		if (cp > buf && cp[-1] == '\n')
		{
			cp--;
			newline = 1;
		}
		while (cp > buf)
			putchar(*--cp);
		if (newline)
			putchar('\n');
	}
}

main(int argc, char** argv)
{
	if (argc > 1)
		while (--argc > 0)
			rev(*++argv);
	else
		rev("-");
	exit(EXIT_SUCCESS);
}
