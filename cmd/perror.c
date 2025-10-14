#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv)
{
	extern	int	errno;

	while (--argc > 0)
	{
		errno = atoi(*++argv);
		perror(*argv);
	}
	exit(0);
}
