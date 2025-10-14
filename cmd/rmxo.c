/*
 *	Remove system specific files.
 */
#include	<sys/types.h>
#include	<sys/stat.h>
#include	<magic.h>
#include	<ftw.h>

int		rmlx();
int		pretend = 0;
int		verbose = 0;

main(argc, argv)
int	argc;
char	**argv;
{
	register char	*op;

	argc--, argv++;
	while (**argv == '-')
	{
		op = *argv+1;
		while (*op)
			switch (*op++)
			{
			case 'n':
				pretend++;
			case 'v':
				verbose++;
				break;
			default:
				printf("Illegal option char %c\n", op[-1]);
				exit(1);
			}
		argc--, argv++;
	}

	if (argc > 0)
		while (argc-- > 0)
			ftw(*argv++, rmlx, 40);
	else
		ftw(".", rmlx, 40);
}

int
rmlx(file, statp, type)
char	*file;
struct	stat	*statp;
int	type;
{
	static	char	buf[512];
	register	fd;
	MAGIC		m;

	switch (type)
	{
	case FTW_D:	/* Directory */
	case FTW_DNR:	/* Directory not readable */
	case FTW_NS:	/* Can't stat */
		break;

	case FTW_F:	/* File */
		if ((statp->st_mode&S_IFMT) != S_IFREG)
			break;

		if ((fd = open(file, 0)) < 0)
			break;
#if MAGIC_OFFSET
		if (lseek(fd, MAGIC_OFFSET, 0) == -1)
			break;
#endif
		if (read(fd, &m, sizeof(m)) == sizeof(m)
		 && (m.file_type == RELOC_MAGIC
		 || m.file_type == EXEC_MAGIC
		 || m.file_type == SHARE_MAGIC))
		{
			if (!pretend && unlink(file) == -1)
				perror(file);
			else if (verbose)
				printf("%s\n", file);
		}
		close(fd);
		break;
	}
	return 0;
}
