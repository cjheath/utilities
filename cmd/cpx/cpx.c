/*
 * An extended *nix "cp" command that can overcome readonly targets
 */
#include <stdio.h>
#include <sys/param.h>
#include <errno.h>

#if	defined(SYS5)
#include <sys/types.h>
#include <string.h>
#endif

#include <sys/stat.h>

#if	defined(BSD4_2)
#include <string.h>
#include <sys/dir.h>
#include <sys/time.h>
struct timeval	tv[2];
struct timezone	tz;
#else	/* BSD4_2 */
#include	<dirent.h>
long		now, time();
#if	defined(hpux)
#include	<unistd.h>
struct utimbuf	tm;
#else
int		tm[2];
#endif
#endif	/* BSD4_2 */

#define	BLSIZE	8192
#define	NSIZE	200

int	iflag;
int	rflag;
int	xflag;
int	cflag;

/* 
 * If the file is non-writeable but the directory isn't, remove the 
 * file then replace it.
 */
int	fflag;
int	verbose;	/* -v flag */

char	*ProgName_p;	/* basically, argv[0]. */

main(argc, argv)
	int argc;
	char **argv;
{
	struct stat stb;
	int rc, i;

	setuid(getuid());		/* Don't run suid */
	ProgName_p = argv[0];

	argc--, argv++;
	while (argc > 0 && **argv == '-') {
		(*argv)++;
		while (**argv) switch (*(*argv)++) {

		case 'f':		/* forcefully copy files */
			fflag++; break;

		case 'c':		/* copy only if changed. */
			cflag++; break;

		case 'i':
			iflag++; break;

		case 'r':
			rflag++; xflag++; break;

		case 'v':	/* be verbose about -c flag */
			verbose++;
			break;

		case 'x':	/* Reset mod time to original */
			xflag++; break;

		default:
			goto usage;
		}
		argc--; argv++;
	}
	if (argc < 2) 
		goto usage;
	if (argc > 2 || rflag) {
		if (stat(argv[argc-1], &stb) < 0)
			goto usage;
		if ((stb.st_mode&S_IFMT) != S_IFDIR) 
			goto usage;
	}
	if (xflag) {
#if	defined(BSD4_2)
		gettimeofday(&tv[0], &tz);
#else
#if	!defined(hpux)
		tm[0] = time(0);
#else	/* hpux */
		tm.actime = time(0);
#endif
#endif	/* BSD4.2 */
	}
	rc = 0;
	for (i = 0; i < argc-1; i++)
		rc |= copy(argv[i], argv[argc-1]);
	exit(rc);
usage:
	fprintf(stderr,
		"Usage: %s [ -vcxp ] f1 f2; or %s [ -rxp ] f1 ... fn d2\n",
		ProgName_p, ProgName_p
	);
	fprintf(stderr,
		"\t-c:	copy only if source is different from target\n"
	);
	fprintf(stderr,
		"\t-f:	copy with force (remove file first if necessary).\n"
	);
	fprintf(stderr, "\t-v:	be verbose about copy if changed flag.\n");
	fprintf(stderr, "\t-x:	reset mod. times to that of original.\n");
	exit(1);
}

char	buf[BLSIZE];

copy(from, to)
	char *from, *to;
{
	int fold, fnew, n;
	char *last, destname[NSIZE];
	struct stat stfrom, stto;

	fold = open(from, 0);
	if (fold < 0) {
		Perror(from);
		return (1);
	}
	if (fstat(fold, &stfrom) < 0) {
		Perror(from);
		(void) close(fold);
		return (1);
	}
	if (stat(to, &stto) >= 0 &&
	   (stto.st_mode&S_IFMT) == S_IFDIR) {
		last = strrchr(from, '/');
		if (last) last++; else last = from;
		if (strlen(to) + strlen(last) >= NSIZE - 1) {
			fprintf(stderr, "cp: %s/%s: Name too long", to, last);
			(void) close(fold);
			return(1);
		}
		(void) sprintf(destname, "%s/%s", to, last);
		to = destname;
	}
	if (rflag && (stfrom.st_mode&S_IFMT) == S_IFDIR) {
		(void) close(fold);
		if (stat(to, &stto) < 0) {
			if (mkdir(to, (int)stfrom.st_mode) < 0) {
				Perror(to);
				return (1);
			}
			if (xflag && rflag && getuid() == 0)
				chown(to, stfrom.st_uid, stfrom.st_gid);
		} else if ((stto.st_mode&S_IFMT) != S_IFDIR) {
			fprintf(stderr, "cp: %s: Not a directory.\n", to);
			return (1);
		}
		return (rcopy(from, to));
	}
	if (stat(to, &stto) >= 0) {
		if (stfrom.st_dev == stto.st_dev &&
		   stfrom.st_ino == stto.st_ino) {
			fprintf(stderr, "cp: Cannot copy file to itself.\n");
			(void) close(fold);
			return (0);
		}
		if (iflag) {
			int i, c;

			fprintf (stderr, "overwrite %s? ", to);
			i = c = getchar();
			while (c != '\n' && c != EOF)
				c = getchar();
			if (i != 'y') {
				(void) close(fold);
				return(1);
			}
		}
		if (cflag)
		{
			/*
			 * Compare the two files and copy only if different
			 */
			static	char	buf2[BLSIZE];
			int		n2;

			if ((fnew = open(to, 0)) < 0)
			{
				Perror(to);
				(void) close(fold);
				return 1;
			}

			while ((n = read(fold, buf, BLSIZE)) >= 0
			    && (n2 = read(fnew, buf2, BLSIZE)) > 0
			    && n == n2
			    && memcmp(buf, buf2, n) == 0)
				;
			if (n == 0 && n2 == 0)
			{
				/* Files same, not changed */
				(void) close(fold);
				(void) close(fnew);
				if (verbose)
					printf(
						"%s: %s and %s identical, not copying.\n",
						ProgName_p, from, to
					);


				return 0;
			}
			(void) close(fnew);
			if (n < 0)
			{
				Perror(from);
				close(fold);
				return 1;
			}
			if (n2 < 0)
			{
				Perror(to);
				close(fold);
				return 1;
			}
			(void) lseek(fold, 0L, 0);
		}
	}
	if (verbose > 1)
		printf("%s: copying %s to %s.\n", ProgName_p, from, to);
	if ((fnew = creat(to, (int)stfrom.st_mode)) < 0)
	{
		/* 
		 * We don't have write permission on the file, do we 
		 * have it on the directory?  If so, remove the file 
		 * and replace it.
		 */
		if (fflag && (stto.st_mode&S_IFMT) == S_IFREG)
		{
			unlink(to);	/* Don't unlink a directory! */
			fnew = creat(to, (int)stfrom.st_mode);
		}
		if (fnew < 0)
		{
			Perror(to);
			(void) close(fold); return(1);
		}
	}

	if (stfrom.st_size != 0 && (long)lseek(fnew, 0L, 1) != 0L)
		if (lseek(fnew, 0L, 0) < 0)
			perror("impossible lseek error");

	for (;;) {
		n = read(fold, buf, BLSIZE);
		if (n == 0)
			break;
		if (n < 0) {
			Perror(from);
			(void) close(fold); (void) close(fnew); return (1);
		}
		if (write(fnew, buf, n) != n) {
			Perror(to);
			(void) close(fold); (void) close(fnew); return (1);
		}
	}
	(void) close(fold); (void) close(fnew);
	if (xflag) {
		setuid(0);		/* Run suid if possible */
#if	defined(BSD4_2)
		if (rflag)
			tv[0].tv_sec = stfrom.st_atime;
		tv[1].tv_sec = stfrom.st_mtime;
		if (utimes(to, tv) < 0)
#else	/* BSD4_2 */
#if	!defined(hpux)
		if (rflag)
			tm[0] = stfrom.st_atime;
		tm[1] = stfrom.st_mtime;
		if (utime(to, tm) < 0)
#else	/* hpux */
		if (rflag)
			tm.actime = stfrom.st_atime;
		tm.modtime = stfrom.st_mtime;
		if (utime(to, &tm) < 0)
#endif
#endif	/* BSD4_2 */
		
		{
			if (errno != EPERM)
				Perror(to);
			else
				fprintf(
					stderr,
					"cp: %s: cannot reset time\n",
					to
				);
		}
		setuid(getuid());	/* out of suid again */
		if (rflag && getuid() == 0)
			chown(to, stfrom.st_uid, stfrom.st_gid);
	}
	return (0);
}

rcopy(from, to)
	char *from, *to;
{
	DIR *fold = opendir(from);
#if	defined(SYS5)
	struct dirent *dp;
#else
	struct direct *dp;
#endif
	int errs = 0;
	char fromname[BUFSIZ];

	if (fold == 0) {
		Perror(from);
		return (1);
	}
	for (;;) {
		dp = readdir(fold);
		if (dp == 0) {
			closedir(fold);
			return (errs);
		}
		if (dp->d_ino == 0)
			continue;
		if (!strcmp(dp->d_name, ".") || !strcmp(dp->d_name, ".."))
			continue;
		if (strlen(from) + 1 + strlen(dp->d_name) >= BUFSIZ - 1) {
			fprintf(stderr, "cp: %s/%s: Name too long.\n",
			    from, dp->d_name);
			errs++;
			continue;
		}
		(void) sprintf(fromname, "%s/%s", from, dp->d_name);
		errs += copy(fromname, to);
	}
}

Perror(s)
	char *s;
{

	fprintf(stderr, "cp: ");
	perror(s);
}

#if	defined(need_mkdir)
mkdir(d, mode)
char	*d;
int	mode;
{
	char	cmd[200];

	sprintf(cmd, "mkdir %s", d);
	if (system(cmd) != 0)
		return(-1);
	else
		return(0);

	if (chmod(d, mode) < 0)
		return (-1);
}
#endif	/* need_mkdir */
