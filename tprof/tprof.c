#include	<stdio.h>
#include	<stdlib.h>
#include	<stddef.h>
#include	<unistd.h>
#include	<string.h>

#include	"tmon.h"

#define	CMDPROTO	"nm -n %s |grep -i ' [WT] '"

char*	progfile = "a.out";
char*	proffile = "tmon.out";

typedef	struct
{
	unsigned short*	addr;
	char*		name;
} SymbolT;

SymbolT*	syms;		/* Array of pointers to symbols */
int		symsused;	/* Number of symbols used in last block */
int		symsalloc;	/* Number of symbol blocks allocated */

struct tmon_hdr	header;

void		AddSym(unsigned short* addr, char* name);
int		ReadSyms(char* file);
void		DumpProfile(FILE* fp, int sortcol);
void		CheckHeader(FILE* fp);

int		MemProf;
int		SkipHeadings;
int		CPlusPlus;
int		NameColumn;

void
main(int argc, char** argv)
{
	FILE*	fp;
	int	sortcol = -1;
	int	sort_name = 0;
	char*	cp;

	for (argc--, argv++; argc > 1; argc--, argv++)
	{
		cp = *argv+1;
		switch (**argv)
		{
		case '-':
			while (*cp != '\0')
			switch (*cp++)
			{
			case 'm':
				MemProf = 1;
				break;
			case 'h':
				SkipHeadings = 1;
				break;
			case 'f':
				CPlusPlus = 1;
				break;
			}
			continue;

		case '+':
			if (*cp == 'n')
				sort_name = 1;
			else if (*cp == '\0'
			     || (sortcol = atoi(cp)) < 0)
				sortcol = 0;
			continue;

		default:
			break;
		}
		break;
	}

	if (sortcol > (NameColumn = MemProf ? 8 : 5))
	{
		fprintf(
			stderr,
			"Invalid sort column (1..%d) ignored\n",
			NameColumn
		);
		sortcol = -1;
	}
	if (sort_name)
		sortcol = NameColumn;

	if (argc >= 1)
		progfile = argv[0];
	if (argc >= 2)
		proffile = argv[1];

	if (access(progfile, R_OK))
	{
		perror(progfile);
		exit(EXIT_FAILURE);
	}
	if ((fp = fopen(proffile, "r")) == NULL)
	{
		perror(proffile);
		exit(EXIT_FAILURE);
	}

	
	if (!ReadSyms(progfile))
		exit(EXIT_FAILURE);

	DumpProfile(fp, sortcol);
	exit(0);
}

void
AddSym(unsigned short* addr, char* name)
{
	SymbolT*	newsyms;

	if (symsused == symsalloc)
	{
		/* Allocate a new symbol block array */
		symsalloc = ROUNDUP(symsalloc+1, 512);
		newsyms = malloc(symsalloc*sizeof(SymbolT));
		memcpy(newsyms, syms, symsused*sizeof(SymbolT));
		free(syms);
		syms = newsyms;
	}

	syms[symsused].addr = addr;
	syms[symsused++].name = name;
}

/*
 * Read symbols from file using a pipe from "nm".
 * Since we will never free the symbol table we allocate names into
 * blocks which we don't record the addresses of.
 */
int
ReadSyms(char* file)
{
	char*	cmdproto = CMDPROTO;
	char*	cmd = malloc(strlen(cmdproto)+strlen(file)+3);
	char	buf[512];	/* for large demangled names */
	FILE*	fp;
	long	address;
	char*	cp;
	char*	stringbuf = 0;
	char*	stringnext = 0;
	char*	stringend = 0;
	int	offset;

	sprintf(cmd, cmdproto, file);
	if ((fp = popen(cmd, "r")) == NULL)
	{
		perror(cmd);
		return 0;
	}
	while (fgets(buf, sizeof(buf), fp) != NULL)
	{
		if (sscanf(buf, "%lx %*c %n", &address, &offset) != 1)
		{
			fprintf(stderr, "format error in nm output: %s\n", buf);
			return 0;
		}
		if ((cp = strrchr(buf+offset, '\n')) != 0)
			*cp = '\0';	/* Nullify the newline */

		/* Check string space */
		if (!stringbuf || stringnext+strlen(buf+offset)+1 > stringend)
		{		/* Allocate a new block for strings */
			stringbuf = stringnext = malloc(8192);
			stringend = stringbuf+8192;
		}

		/* Stash the string */
		strcpy(stringnext, buf+offset);
		AddSym((unsigned short*)address, stringnext);
		stringnext += strlen(stringnext)+1;
	}
	return 1;
}

void
CheckHeader(FILE *fp)
{
	if (fread(&header, sizeof(header), 1, fp) != 1)
	{
		perror("Short file");
		exit(EXIT_FAILURE);
	}

	if (strncmp(header.magic, TMON_MAGIC, strlen(TMON_MAGIC)) != 0)
	{
		fprintf(stderr, "Not a tmon file\n");
		exit(EXIT_FAILURE);
	}
}

void
DumpProfile(FILE* fp, int sortcol)
{
	struct funcentry	fe;
	int			hi, lo, mid;
	long long		selftime;
	FILE*			ofp = stdout;

	CheckHeader(fp);

	if (SkipHeadings)
		;
	else if (MemProf)
	{
		printf(
			"Number of Allocs:\t%8ld\n"
			"Total allocated:\t%8ld\n"
			"Total Freed:\t\t%8ld\n"
			"Peak Usage:\t\t%8ld\n\n",
			header.total_allocs,
			header.total_malloc,
			header.total_free,
			header.peak
		);
		printf(	"  calls unfreed    peak      #mallocs\t       bytes\n"
			"\t\t  delta   total   child   total   child\n\n");
	}
	else
		printf("calls\ttotal\t\tself\t\tchild\t\tname\n");

	if (sortcol < 0)
		sortcol = 2;	// Default sort column

	if (sortcol)
	{
		char	cmd[128];

		fflush(ofp);
		sprintf(
			cmd,
			"sort +%d%s%s",
			sortcol-1,
			sortcol < NameColumn ? "rn" : "d",
			CPlusPlus ? "| c++filt" : ""
		);
		if ((ofp = popen(cmd, "w")) == NULL)
		{
			perror(cmd);
			return;
		}
	}

	while (fread(&fe, offsetof(struct funcentry, link), 1, fp) == 1)
	{
		lo = 0;
		hi = symsused;
		while (hi >= lo)
		{
			mid = (lo+hi)/2;
			if (fe.selfpc < syms[mid].addr)
				hi = mid-1;
			else if (fe.selfpc > syms[mid].addr)
				lo = mid+1;
			else
				goto found;
		}
		/* assert(hi < lo) */
		mid = lo;
		if (hi < symsused && fe.selfpc < syms[lo].addr)
			mid = hi;
		if (mid < 0 || mid >= symsused)
		{
			fprintf(stderr, "address 0x%08lX not found\n", (long)fe.selfpc);
			continue;
		}

	found:
		selftime = fe.totaltime-fe.childtime;
		if (mid < 0 || mid >= symsused)
		{
			fprintf(stderr, "Binary search screwed\n");
			continue;
		}

		if (!MemProf)
		{
			fprintf(ofp,
				"%ld\t%ld.%06ld\t%ld.%06ld\t%ld.%06ld"
				"\t%s"
				"\n",
				fe.count,
				(long)(fe.totaltime/1000000LL),
				(long)(fe.totaltime%1000000LL),
				(long)(selftime/1000000LL),
				(long)(selftime%1000000LL),
				(long)(fe.childtime/1000000LL),
				(long)(fe.childtime%1000000LL),
				syms[mid].name
			);
		}
		else
		{
			fprintf(ofp,
				"%7ld %7ld %7ld %7d %7d %7ld %7ld  %s\n",
				fe.count,
				fe.self_mem_delta,
				fe.delta_peak,
				fe.self_allocs,
				fe.child_allocs,
				fe.self_mem_alloced,
				fe.child_mem_alloced,
				syms[mid].name
			);
		}
	
	}
	if (ofp != stdout)
		pclose(ofp);
}
