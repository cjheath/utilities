#include	<stdio.h>
#include	<sys/utsname.h>

main()
{
	struct	utsname	u;
	int		r;

	if (uname(&u))
		perror("uname");
	printf(
		"Name of this OS: %s, "
		"Name of this network node: %s, "
		"Release level: %s, "
		"Version level: %s, "
		"Hardware type: %s\n",
		u.sysname,
		u.nodename,
		u.release,
		u.version,
		u.machine
	);
}
