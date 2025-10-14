/*
 * $Id: chogm.c,v 2.3 89/01/16 09:14:38 brian Exp $";
 *
 * chogm.c
 *	Change the ownership and/or group and/or access modes of files
 *	and directories recursively.
 *
 *	Usage:
 *	    chogm [-o owner] [-g group] [-m NNN] [-m [ugoa][+-=][rwxst] ] files
 *
 *	Other options exist!  See usage() below for a complete summary.
 *
 *	Notes:
 *	If a file argument doesn't exist, it is checked to see if it is
 *	a mode, user or group (in that order) and used appropriately.
 *	(This allows the command syntax of the less powerful HP
 *	CONTRIB chall command to work for chogm).
 *	Flag arguments may be repeated inside the files list, but the -{ogm}
 *	flag must be used to avoid the nasty ambiguities that might otherwise
 *	arise.  This is an undocumented feature.
 *	The user and/or group may be numbers, which are interpreted correctly
 *	as numeric user/group ids if a user of that name does not exist in
 *	the password file.  Numeric uid/gids need the -og flags.
 *	Filenames starting in - may be preceded by the special flag "--" to
 *	avoid the usage message.
 *	The owner and group are treated much as chown(1) and chgrp(1);
 *	the file mode is as in chmod(1).
 *	NB: Uses System V library function recursive descent function ftw().
 *
 *	Examples:
 *		chogm cjh redgum file1 dir1
 *		chogm -l uucp go-w ~uucp
 *		chogm guest other -w ~guest
 *		chogm -g uucp -w /usr/spool/uucppublic -m +w /tmp/uucptmp
 *		chogm root -w -- --READ_ME--
 *	In creating fred's account:
 *		chogm -l fred -u 022 ~fred
 *
 *	Author:	Clifford Heath;   hacks by Brian Coogan (hpausla!brian).
 *		Hewlett Packard Australian Software Operation.
 */

#include <sys/types.h>
#include <sys/stat.h>
#include <stdio.h>
#include <errno.h>
#include <ftw.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include <sys/resource.h>

#define	NAME_BUF	1024			/* Size of filename buffer */
#define	odigit(c)	((c)>='0' && (c)<'8')	/* Octal digit */
#define	S_ISUGID	(S_ISUID|S_ISGID)	/* Setuid/setgid */

int		mode_off;	/* Chmod modes off */
int		mode_on;	/* Chmod modes on */
int     	uid = -1,	/* Uid/Gid to change to, -1 if not changing */
		gid = -1;
int		mflag = 0;	/* Set if changing modes */
int		verbose = 0;	/* Set to log successfully changed file names */
int		recurse = 1;	/* True to recurse */
int		umasking = 0;	/* Masking as if by umask */
int		mask = 0;	/* umask value for above */
int		suid_warn = 0;	/* Warn if file is setuid/gid */
int		suid_keep = 0;	/* Don't change setuid/gid files */
int		suid_sshh = 0;	/* Don't warn non-root on setuid/gid files */

int		wasuid = 0;	/* Last argument was a user id */
int		isuid = 0;	/* This argument is a user id */
int		Uid;		/* Current user id */

int		change();
void		call_change();
char		*Name;		/* Global version of argv[0] */
struct	passwd  *pswd, *getpwnam();
struct	group   *grp, *getgrnam();
char		*strchr(), *strrchr();


main(argc, argv)
int     argc;
char	*argv[];
{
	register char	*p;
	int		seenfile = 0;

#ifdef	lint
	p = RcsId;
#endif	/* lint */

	/*
	 *	Save program name for error messages.
	 */
	if ((Name = strrchr(argv[0], '/')) == (char *) 0)
		Name = argv[0];
	else
		Name++;

	Uid = getuid();


	/*
	 *	Must have something to do and something to do it to.
	 */
	if (argc < 3)
		usage('\0');

	argc--, argv++;
	while (argc > 0)
	{
		wasuid = isuid;
		isuid = 0;

		/*
		 *	Skip arguments that got removed (ie: . and ..)
		 */
		if (**argv == '\0')
		{
			argv++, argc--;
			continue;
		}

		if (**argv == '-' && argv[0][1] != '\0')
		{
			p = argv[0]+1;
			argc--, argv++;
			while (*p) switch (*p++)
			{
			case 'u':		/* Owner (user) */
			case 'o':		/* Owner */
				if (argc <= 0)
				{
					error("Missing name for -o\n");
					exit(1);
				}
				if (!isuser(*argv))
				{
					error("Invalid user %s\n", *argv);
					exit(1);
				}
				argc--, argv++;
				break;

			case 'l':		/* Owner & Group from passwd */
				if (argc <= 0)
				{
					error("Missing name for -L\n");
					exit(1);
				}
				if (!isloginuser(*argv))
				{
					error("Invalid user %s\n", *argv);
					exit(1);
				}
				argc--, argv++;
				break;

			case 'g':		/* Group */
				if (argc <= 0)
				{
					error("Missing name for -g\n");
					exit(1);
				}
				if (!isgroup(*argv))
				{
					error("Invalid group %s\n", *argv);
					exit(1);
				}
				argc--, argv++;
				break;

			case 'm':		/* Mode */
				if (argc <= 0)
				{
					error("Missing mode for -m\n");
					exit(1);
				}
				getmode(*argv);
				mflag = 1;
				argc--, argv++;
				break;

			case 'r':	/* Allow chmod-like shorthand */
			case 'w':
			case 'x':
			case 't':
			case 's':
				getmode(argv[-1]);
				mflag = 1;
				p = "";
				break;

			case 'U':	/* Change creation umask */
				mask = atoo(*argv);
				if (mask > 01000 || mask < 0)
				{
					error("illegal octal umask value 0%2o",
						mask
					);
					exit(1);
				}
				mask = ~mask;
				umasking++;
				argc--, argv++;
				break;

			case 'v':	/* Print file names as changed */
				verbose = 1;
				break;

			case 'n':	/* Don't recurse */
				recurse = 0;
				break;

			case 'P':	/* Don't touch setuid/gid files */
				suid_keep = 1;
				break;

			case 'W':	/* Warn about setuid/gid files */
				suid_warn = 1;
				break;

			case 'Q':	/* Don't warn non-root re setuid/gid */
				suid_sshh = 1;
				break;

			case '-':	/* Next arg is a file */
				seenfile = 1;
				break;

			default:
				usage('\0');
			}
			continue;
		}
		else if (**argv == '-')
		{
			char	buf[NAME_BUF];
			int	len;

			/*
			 *	We had a "-" argument, read names from stdin.
			 */
			while (fgets(buf, NAME_BUF, stdin) != NULL)
			{
				len = strlen(buf);

				/*
				 *	Check for filenames > NAME_BUF.
				 *	Shouldn't mind strings terminated by
				 *	EOF, but does....
				 */
				if (len == NAME_BUF-1)
				{
					error("filename too long, skipped: %s",
						buf
					);
					continue;
				}
				if (buf[len-1] == '\n')
					buf[--len] = '\0';
				if (len == 0)	/* blank lines are OK? */
					continue;

				call_change(buf);
				seenfile = 1;
			}

			if (--argc <= 0)
				break;
			argv++;
			continue;
		}

		/*
		 *	If the file doesn't exist, it may be a user/group/mode
		 *	argument.  Check to see that it's legal.  If we have
		 *	a owner already, then force it to be a group.
		 */
		if (access(*argv, 0) < 0)
		{
			if (seenfile)
				goto badfile;

			/*
			 *	See if it's a numeric mode first
			 */
			if (all(*argv, "01234567"))
				goto mode;
			/*
			 *	If last arg was a user id, try for group only
			 */
			else if (!wasuid && isuser(*argv))
				;
			/*
			 *	Is it a group?
			 */
			else if (isgroup(*argv))
				;
			/*
			 *	Else it has to be a mode or we complain
			 */
			else if (in(*argv, "=-+"))
			{
			 mode:
				getmode(*argv);
				mflag = 1;
			}
			else
			{
				/*
				 *	You blew it, Mr. User...
				 */
			  badfile:
				error(
					"%s: No such file%s\n",
					*argv,
					seenfile ? "" : " (or user/group)"
				);
			}
		}
		else
		{
			if (bad_dot_star(argc, argv))
			{
#define DOTMSG	"Warning: ignoring . and .. - use either separately.\n"
				error(DOTMSG);
				seenfile++;
				continue;
			}

			/*
			 *	Process a file/directory.
			 */
			call_change(*argv);
			seenfile = 1;
		}
		argc--, argv++;
	}

	if (! seenfile)
		usage('\0');

	exit(0);
	/* NOT REACHED */
}

char *options[] = {
	"Options:\n",
	"-o owner\tChange file owner to owner;  -u owner does the same\n",
	"-g group\tChange file group to group\n",
	"-m mode\t\tChange file mode to mode, which may be symbolic\n",
	"-l login\tChange file owner & group as if created by login\n",
	"-U umask\tChange file modes as if created with umask\n",
	"-v\t\tLog names of changed files\n",
	"-n\t\tDon't recurse down directories\n",
	"-P\t\tPreserve setuid/setgid information\n",
	"-W/-Q\t\tDo/don't warn about setuid/setgid information changes\n",
	"-\t\tRead file names from stdin\n",
	"owner\t\tacts like -o owner\n",
	"group\t\tacts like -g group\n",
	"mode\t\tacts like -m mode\n",
	(char *) NULL
};

usage(c)
char	c;
{
	char	**pp;

	if (c != '\0')
		error("Invalid option %c!\n", c);

	fprintf(stderr, "Usage: %s <options> [...] file ...\n", Name);

	for (pp = options;  *pp != (char *) NULL; pp++)
		fprintf(stderr, "%s", *pp);
	exit(1);
}

static int	bothflag = 0;

/*
 *	Set both group and user name, as for a login user.
 */
isloginuser(name)
char	*name;
{
	int	val;

	bothflag = 1;
	val = isuser(name);
	bothflag = 0;

	return (val);
}

/*
 *	Find out if 'name' is a user, if so, install it.
 *	An all numeric userid will first be looked up in the password file,
 *	then used as a literal.
 */
isuser(name)
char	*name;
{
	setpwent();
	pswd = getpwnam(name);
	endpwent();
	if (pswd == (struct passwd *) 0)
	{
		if (bothflag || ! all(name, "0123456789"))
			return 0;
		uid = atoi(name);
		isuid = 1;
		return 1;
	}
	uid = pswd->pw_uid;
	if (bothflag)
		gid = pswd->pw_gid;
	isuid = 1;
	return 1;
}

/*
 *	Find out if 'name' is a group, if so, install it.
 */
isgroup(name)
char	*name;
{
	setgrent();
	grp = getgrnam(name);
	endgrent();
	if (grp == (struct group *) 0)
	{
		if (! all(name, "0123456789"))
			return 0;
		gid = atoi(name);
		return 1;
	}
	gid = grp->gr_gid;
	return 1;
}


/*
 *	Make the changes to the file/dir found by ftw.
 */
change(name, st, type)
char	*name;
struct	stat	*st;
int	type;
{
	int	myuid, mygid;		/* target uid/gid */
	int	mode;			/* target mode */
	int	chowning,		/* set if need to chown */
		chmodding;		/* set if need to chmod */

	switch (type)
	{
	case FTW_F:		/* File */
	case FTW_D:		/* Directory */
		break;

	case FTW_DNR:		/* Non-readable directory */
		error("can't read dir %s, contents unchanged\n", name);
		break;

	case FTW_NS:		/* No stat */
		error("%s: can't stat, not changed\n", name);
		return 0;
	}

	/*
	 *	Work out mode changes.
	 */
	mode = st->st_mode & ~ S_IFMT;
	if (mflag)
		mode = ((mode & ~mode_off) | mode_on);

	if (umasking)
	{
		/*
		 *	Or all the rwx groups together...
		 */
		int t = (mode | mode >> 3 | mode >> 6) & 07;

	 	/*
		 *	...and duplicate the result into each rwx group,
		 *	keeping suid information not explicitly umasked off.
		 */
		t = t | t << 3 | t << 6;
		mode = ((mode & (S_ISUGID|S_ISVTX)) | t) & mask;
	}
	chmodding = mode != (st->st_mode & ~S_IFMT);

	/*
	 *	Work out changes for uid/gid information.
	 */
	myuid = uid != -1 ? uid : st->st_uid;
	mygid = gid != -1 ? gid : st->st_gid;
	chowning = (myuid != st->st_uid || mygid != st->st_gid);

	/*
	 *	Check setuid/gid information if file was setuid or setgid.
	 */
	if (
		(st->st_mode & S_ISUGID)
		&&
		check_suid(name, st, mode, chowning, chmodding, myuid, mygid)
	)
		return(0);

	/*
	 *	Do nothing...
	 */
	if (! chowning && ! chmodding)
		return 0;

	/*
	 *	Only change file mode if it's not already what we want.
	 *	Chmod first as we may not own the file in a minute, and
	 *	then we won't be able to.
	 */
	if (chmodding && chmod(name, mode) < 0)
	{
		Perror(name);

		if (errno == EPERM) /* Only give one error per file */
			return 0;
	}

	/*
	 *	Only change owner/group if we need to.
	 */
	if (chowning && chown(name, myuid, mygid) < 0)
	{
		Perror(name);
		return 0;
	}

	/*
	 *	Print file name (if we got here, it was successfully changed).
	 *	Failures are logged on stderr above.
	 */
	if (verbose)
		printf("%s\n", name);

	return 0;
}

/*
 *	Return true if any char from c is in s.
 */
in(s, c)
register char	*s, *c;
{
	register char	*cp;

	for (; *s != '\0'; s++)
		for (cp = c; *cp != '\0'; )
			if (*cp++ == *s)
				return 1;
	return 0;
}

/*
 *	Return true if all chars from s are in c.
 */
all(s, c)
register char	*s, *c;
{
	register char	*cp;

	for (; *s != '\0'; s++)
	{
		for (cp = c; *cp != '\0'; cp++)
			if (*cp == *s)
				break;
		if (*cp == '\0')
			return 0;
	}
	return 1;
}


/*
 *	Parse chmod style modes and set mode_on and mode_off accordingly.
 */
getmode(s)
char	*s;
{
	/* [ugoa][-+=][rwxst] */
	char	*ugo = "ugo";
	char	*rwxts = "rwxts";
	char	*p;
	register i;
	int	on;
	int	ugo_set;
	int	value;
	int	my_mode_off, my_mode_on;

	if (odigit(s[0]) && odigit(s[1]) && odigit(s[2]))
	{
		/*
		 *	NB: Setuid/gid bit is always killed with octal mode.
		 */
		my_mode_on = atoo(s);
		my_mode_off = 07777;
		goto wrap_up;
	}

	my_mode_on = mode_on;
	my_mode_off = mode_off;
 again:
	if (strchr(ugo, *s))
	{
		ugo_set = 0;
		while (p = strchr(ugo, *s++))
			ugo_set |= 01 << (p-ugo);
		s--;
	}
	else
	{
		if (*s == 'a')
			s++;
		ugo_set = 07;
	}

	/*
	 *	Look for the + - or =
	 */
	if (*s == '=')
	{
		if (ugo_set & 01)
			my_mode_off |= S_ISUID | S_ISVTX | 0700;
		if (ugo_set & 02)
			my_mode_off |= S_ISGID | 0070;
		if (ugo_set & 04)
			my_mode_off |= 0007;
		on = 1;
	}
	else if (*s == '-')
		on = 0;
	else if (*s == '+')
		on = 1;
	else
	{
	bad:	error("invalid mode %c, use NNN or [ugoa][=-+][rwxts]\n", *s);
		exit(1);
	}
	s++;

	/*
	 *	Look for rwxts characters.
	 */
	value = 0;
	while (*s && (p = strchr(rwxts, *s)))
	{
		switch (p-rwxts)
		{
		case 0:						/* Read */
			for (i = 0; i < 3; i++)
				if (ugo_set & (01<<i))
					value |= S_IREAD >> (i*3);
			break;
		case 1:						/* Write */
			for (i = 0; i < 3; i++)
				if (ugo_set & (01<<i))
					value |= S_IWRITE >> (i*3);
			break;
		case 2:						/* Execute */
			for (i = 0; i < 3; i++)
				if (ugo_set & (01<<i))
					value |= S_IEXEC >> (i*3);
			break;
		case 3:						/* Sticky */
			value |= S_ISVTX;
			break;
		case 4:						/* Set[ug]id */
			if (ugo_set&01)
				value |= S_ISUID;
			if (ugo_set&02)
				value |= S_ISGID;
			break;
		default:
			goto bad;
		}
		s++;
	}

	/*
	 *	Set my_mode_on and my_mode_off.
	 */
	if (on)
	{
		my_mode_on |= value;
		my_mode_off &= ~value;
	}
	else
	{
		my_mode_on &= ~value;
		my_mode_off |= value;
	}

	if (*s == ',')
	{
		s++;
		goto again;
	}
	if (*s)
		goto bad;
	/*
	printf("mode_on = 0%o, mode_off = 0%o\n", my_mode_on, my_mode_off);
	 */
  wrap_up:
	mode_on = my_mode_on;
	mode_off = my_mode_off;
}

/*
 *	Print an error message, preceded by the program name.
 */
/* VARARGS 1 */
error(fmt, a1, a2, a3)
char	*fmt;
int	a1;
int	a2;
int	a3;
{
	fprintf(stderr, "%s: ", Name);
	fprintf(stderr, fmt, a1, a2, a3);
}

/*
 *	Print a system error message, preceded by the program name.
 */
Perror(str)
char	*str;
{
	fprintf(stderr, "%s: ", Name);
	perror(str);
}


/*
 *	Do the real work - call ftw() or change() directly.
 */
void
call_change(file)
char	*file;
{
	static	int	nofile = 0;
	struct	stat	stb;
	int		type;

	/*
	 *	Check that they're doing something!
	 */
	if (! umasking && ! mflag && uid == -1 && gid == -1)
	{
		error("chown/chgrp/chmod to what?\n");
		usage('\0');
	}
				
	/*
	 *	Call ftw() if recursing down directories.
	 */
	if (recurse)
	{
		if (nofile == 0)
		{
			struct rlimit	rlimit;
			if (getrlimit(RLIMIT_NOFILE, &rlimit) != 0)
				nofile = 20;
			else
				nofile = rlimit.rlim_cur;
		}

		(void) ftw(file, change, nofile-3);
		return;
	}

	/*
	 *	Call change() directly if not recursing.
	 */
	if (stat(file, &stb) < 0)
		type = FTW_NS;
	else
	{
		if ((stb.st_mode & S_IFMT) == S_IFDIR)
			type = FTW_D;
		else
			type = FTW_F;
	}

	(void) change(file, &stb, type);
}


atoo(str)
char	*str;
{
	int	o = 0;
	char	*p = str;

	while (*p != '\0')
	{
		if (! odigit(*p))
			return -1;
		o *= 8;
		o += *p++ - '0';
	}
	return o;
}


/*
 *	Warn if setuid/setgid information would be lost on chown,
 *	or if the user asked to be warned about setuid/gid files.
 *	A true return value causes the file to remain unchanged.
 *	Called from change().
 */
check_suid(name, st, mode, chowning, chmodding, myuid, mygid)
char		*name;
struct stat	*st;
int		mode;
int		chowning;
int		chmodding;
int		myuid, mygid;
{
	int	suid_bits = st->st_mode & S_ISUGID; /* suid/gid bits in mode */
	char	*msg;				    /* Message to print */
	char	*lost;				    /* What was lost */

	/*
	 *	We warn if the warning was asked for, or if setuid info
	 *	that wasn't removed intentionally would be lost.
	 */
	if (
		suid_warn
		||
		(!suid_sshh && Uid != 0 && chowning && (suid_bits & mode))
	)
	{

		switch (mode & S_ISUGID)
		{
		case S_ISUID:
			msg = "setuid";
			break;

		case S_ISGID:
			msg = "setgid";
			break;

		case S_ISUGID:
			msg = "setuid/setgid";
			break;
		}

		/*
		 *	Non-root chown/chmod.
		 */
		if (Uid != 0 && chowning)
		{
			if (mode & S_ISUGID & mode_on)
				lost = " not set!"; /* redundant set */
			else
				lost = " lost"; /* setuid bits lost */
		}
		else if (Uid != 0 && chmodding)
			lost = " - mode changed";

		/*
		 *	Root chown/chmod.
		 */
		else if (Uid == 0 && chowning)
		{
			int o = (mode & S_ISUID) && myuid != st->st_uid;
			int g = (mode & S_ISGID) && mygid != st->st_gid;

			if (o && g)
				lost = " - owner & group changed";
			else if (o)
				lost = " - owner changed";
			else if (g)
				lost = " - group changed";
		}
		else if (Uid == 0)
			lost = " - remains";
		else
			lost = ""; /* must have given suid_warn */

		fprintf(stderr, "%s: warning - %s information%s\n",
			name,
			msg,
			suid_keep ? "" : lost
		);
	}

	if (suid_keep)
		return 1;

	return(0);
}


#define	strequal(s1, s2)	(strcmp(s1, s2) == 0)
#define isdotfile(f)		(strequal(f, ".") || strequal(f, ".."))

/*
 * Check that the user didn't give an argument of ".*" which expands to
 * include both directory dotfiles (ie: . and ..).
 * This is to prevent a naive user recursing down ..  and changing
 * ownership on many more files than was intended by giving an argument
 * of ".*" in an attempt to fix ownership of .profile etc.
 *
 * True is returned if the argument is "bad".  The argument is "bad" if
 * it is . or .. and both . and .. from the same directory are present in
 * the argument list.  The later . or .. is removed from argv.
 * A sophisticated user may still use an argument of . to affect files in
 * the current directory, and it is easily possible to get around these
 * checks - they're only intended to stop accidental recursing.
 */
bad_dot_star(argc, argv)
int     argc;
char	**argv;
{
	char	*curarg = *argv;
	int	bothdots = 0;
	int	samedir();		/* FORWARD true iff both same dir */
	char	*basename();		/* FORWARD returns basename part */

	if (! isdotfile(basename(curarg)))
		return(0);

	for (argv++; --argc > 0; argv++)
	{
		if (
		    	isdotfile(basename(*argv))
		    	&&
		    	! strequal(*argv, curarg)
		    	&&
		    	samedir(*argv, curarg)
		)
		{
			bothdots = 1;
			break;
		}
	}
	if (! bothdots)
		return 0;
	/*
	 *	Remove both arguments from the argument list by making their
	 *	first byte null.
	 *	We have to remove the second because later on we can't
	 *	see the other associated dotfile (it's earlier in
	 *	argv).  Removing the first is only done for symmetry.
	 */
	*argv[0] = curarg[0] = '\0';
	return 1;
}


/*
 * Returns the basename (file name part) of the path in the string s.
 */
char *
basename(s)
char	*s;
{
	char	*p = s;

	while (*s != '\0')
	{
		if (*s == '/')
			p = s+1;
		s++;
	}
	return p;
}


/*
 * Returns true iff the two files named in strings a and b have the same
 * parent directory.  The check is a straight string comparison, it could
 * easily be fooled by giving different names.
 */
int
samedir(a, b)
char	*a, *b;
{
	while (*a == *b)
		a++, b++;
	while (*a != '\0')
		if (*a++ == '/')
			return 0;
	while (*b != '\0')
		if (*b++ == '/')
			return 0;
	return 1;
}
