/*
 *	Ascii dump a wot .dta file.
 */
#include	"unibase.h"
#include	"vbl.h"

VFILE	*v;
char	rec[4096];		/* Should be enough! */
int	len;

main(argc, argv)
int	argc;
char	**argv;
{
	long	l;

	if (argc != 2)
		printf("Usage: %s wotfile\n", argv[0]), exit(1);

	when
	{
	noexception:
		v = vl_open(argv[1]);
		for (l = 1; ; l++)
		{
			len = vl_read(v, l, rec, sizeof(rec));
			if (len > sizeof(rec))
			{
				printf("record %d truncated!\n", l);
				continue;
			}
			if (!len)
				continue;
			dump();
		}
		/* NOTREACHED */

	exception E_BADLNK:
		/* End of file */
		break;

	others:
		raise(AGAIN);	/* Let default exception catcher do it */
		break;
	} endwhen;

	if (v)
		vl_close(v);
	exit(0);
}

dump()
{
	register char	*p;

	for (p = rec; *p != '\0'; p++)
		printf("%d%c", (*p>>2) & 0x3F, ":*#@"[*p&03]);
	printf("\n");

	for (p++; p < rec+len; p += strlen(p)+1)
		printf("%s\n", p);
}
