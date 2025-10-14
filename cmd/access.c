#include	<stdio.h>
#include	<stdlib.h>
#include	<unistd.h>
#include	<errno.h>

main(int argc, char**argv)
{
	if (argc < 3)
	{
		printf("Usage: access file mode\n");
		exit(1);
	}

	long	l = strtol(argv[2], (char**)0, 0);
	int	r = access(argv[1], (int)l);
	printf(
		"access(%s, %d) = %d, errno %d\n",
		argv[1],
		(int)l,
		errno
	);
}
