#include	<signal.h>

main()
{
	if (fork())
		exit(0);
	signal(SIGHUP, SIG_DFL);
	for (;;)
	{
		sleep(60);
		write(1, "", 1);
	}
}

_exitcu()
{
}

_cleanup()
{
}
