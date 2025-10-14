/*
 * $Id$
 *
 *	Stat the given files and list the results.
 */

#include	<stdio.h>
#include	<sys/types.h>
#include	<sys/stat.h>
#define	d	if (dflag)
#define	t	if (tflag)
#define	o	if (oflag)

int	all = 1;		/* All */
int	dflag = 1;		/* Device data */
int	tflag = 1;		/* Times */
int	oflag = 1;		/* Other */

main(argc, argv)
char	**argv;
{
	char	*myname;
	register char	*p;
	register errors = 0;
	struct	stat	sb;

	myname = argv[0];
	for (argc--, argv++; argc > 0; argc--, argv++)
	{
		if (**argv == '-')
		{
			if (all)
				all = dflag = tflag = oflag = 0;

			p = *argv+1;
			while (*p) switch (*p++)
			{
			case 'd':
				dflag = 1;
				break;
			case 't':
				tflag = 1;
				break;
			case 'o':
				oflag = 1;
				break;
			case 'a':
				dflag = tflag = oflag = all = 1;
				break;
			default:
				fprintf(stderr, "Usage: %s [ -dto ] [ file | filedescriptor ... ]\n", myname);
				exit(1);
			}
			continue;
		}

		if (stat(*argv, &sb) == -1)
		{
			if (**argv >= '0' && **argv <= '9')
				if (fstat(atoi(*argv), &sb) != -1)
					goto ok;
			perror(*argv);
			errors++;
		}
	ok:
		printf("%s {\n", *argv);
		d printf("\tdev_t	st_dev = %d\n", sb.st_dev);
		d printf("\tino_t	st_ino = %d\n", sb.st_ino);

		o printf("\tushort	st_mode = %#o\n", sb.st_mode);
		o printf("\tshort	st_nlink = %d\n", sb.st_nlink);

		o printf("\tushort	st_uid = %d\n", sb.st_uid);
		o printf("\tushort	st_gid = %d\n", sb.st_gid);

		d printf("\tdev_t	st_rdev = %d\n", sb.st_rdev);
		o printf("\toff_t	st_size = %d\n", sb.st_size);
		t printf("\ttime_t	st_atime = %s", ctime(&sb.st_atime));
		t printf("\ttime_t	st_mtime = %s", ctime(&sb.st_mtime));
		t printf("\ttime_t	st_ctime = %s", ctime(&sb.st_ctime));
		o printf("\tlong	st_blksize = %d\n", sb.st_blksize);
		o printf("\tlong	st_blocks = %d\n", sb.st_blocks);
#if 0 /* HPUX */
		if (sb.st_remote)
		{
					/* Set if file is remote */
		   d printf("\tuint	st_remote:1 = %d\n", sb.st_remote);
					/* ID of device containing */
		   d printf("\tdev_t	st_netdev = %d\n", sb.st_netdev);
					/* Inode number of net special file */
		   d printf("\tino_t	st_netino = %d\n", sb.st_netino);
		}
#endif
		printf("};\n");
	}
	exit(errors);
}
