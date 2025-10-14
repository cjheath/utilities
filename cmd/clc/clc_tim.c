/*
 * Program to print various statistics about lines of code and comments
 * in a C source file (or any source file that uses /'s and *'s to delimit
 * comments).
 *
 * Written by Keith Glennan, January 1984.
 *
 */

#include	<stdio.h>
#include	<ctype.h>

#define		TRUE		1
#define		FALSE		0

#define		LINE_LENGTH	256	/* Max length of lines in source file */

short		Nbr_files;		/* Number of filename arguments	      */

int		Line_cnt = 0;		/* Total line count		      */
int		Blank_cnt = 0;		/* Total blank line count	      */
int		Comm_cnt = 0;		/* Total comment line count	      */
int		Inl_comm_cnt = 0;	/* Total in line comment count	      */
int		Code_cnt = 0;		/* Total ines of code		      */

short		Do_totals;

main(argc, argv)

int	argc;
char	*argv[];
{
	char	*f_name;
	FILE	*fp;

	void	calc_stats();
	void	write_stats();
	void	write_summary();

	if (argc == 1)
	{
		fprintf(stderr, "Usage: %s files...\n", argv[0]);
		exit(1);
	}
	Nbr_files = argc - 1;
	while (--argc)
		if ((fp = fopen(f_name = *++argv, "r")) == NULL)
		{
			perror(f_name);
			continue;
		}
		else
		{
			calc_stats(f_name, fp);
			fclose(fp);
		}

	if (Nbr_files > 1)
		Do_totals = TRUE;
	else
		Do_totals = FALSE;

	write_summary();

	exit(0);
}



/* Calculate the various statistics */

void
calc_stats(f_name, fp)

char	*f_name;
FILE	*fp;
{
	char	in_comment;	/* Flag to denote whether inside a comment   */
	char	found_comm;	/* Flag to denote whether comment on line    */
	char	found_code;	/* Flag to denote whether found code on line */
	char	found_text;	/* Flag to denote whether found text on line */
	char	found_open;	/* have we found an open comment on line? */
	short	line_cnt;	/* Number of lines read			     */
	short	blank_cnt;	/* Number of blank lines found		     */
	short	comm_cnt;	/* Number of comment lines found 	     */
	short	inl_comm_cnt;	/* Number of in line comments found	     */
	short	code_cnt = 0;	/* Number of lines of code (inc. in-line cmt)*/
	short	nbr_closed;	/* Number of comments closed on the current
				   line - used to count multiple in line
				   comments on the same line !		     */

	char	line[LINE_LENGTH];	/* Current text line from file	     */
	char	*cp;
	char	c;
	short	eof;

	in_comment = found_code = FALSE;
	line_cnt = blank_cnt = comm_cnt = inl_comm_cnt = 0;
	
	if ((c = getc(fp)) != EOF)
	{
		ungetc(c, fp);
		eof = FALSE;
	}
	else
		eof = TRUE;

	while (!eof)
	{
		if (fgets(line, sizeof(line), fp) == NULL)
			eof = TRUE;

		if (!eof)
			line_cnt++;

		if (found_code)
			code_cnt++;
		if (in_comment
		    &&
			(strspn(line, "/-* \t\n")
			 !=
			 strlen(line))
		    )
				fprintf(stderr, "%s", line), comm_cnt++;

		if (eof)
			break;

		nbr_closed = 0;
		found_text = FALSE;
		found_open = FALSE;
		found_comm = FALSE;
		found_code = FALSE;

		for (cp = line; *cp != '\0'; cp++)
		{

			if (isspace(*cp))
				continue;

			found_text = TRUE;
		
			if (in_comment)
			{
				if (*cp == '*' && *(cp + 1) == '/')
				{
					in_comment = FALSE;
					if (found_open && !found_code)
						comm_cnt++, found_open = FALSE;
					found_comm = TRUE;
					nbr_closed++;
					cp++;
				}
			}
			else
			{
				if (*cp == '/' && *(cp + 1) == '*')
				{
					in_comment = TRUE;
					found_open = TRUE;
					found_comm = TRUE;
					if (
					    (strspn(cp + 2, "*- \t\n")
					    ==
					    strlen(cp + 2))
					    &&
					    found_code
					    )
						inl_comm_cnt--;

					cp++;
				}
				else
					found_code = TRUE;
			}
		}
		if (!found_text && !in_comment)
			blank_cnt++;
		else
			if (found_comm && found_code)
				inl_comm_cnt++;

		if (nbr_closed-- > 1)
		{
			inl_comm_cnt += nbr_closed;
			comm_cnt -= nbr_closed;
		}
	}

	Line_cnt += line_cnt;
	Blank_cnt += blank_cnt;
	Comm_cnt += comm_cnt;
	Inl_comm_cnt += inl_comm_cnt;
	Code_cnt += code_cnt;

	write_stats(f_name, line_cnt, code_cnt, blank_cnt, comm_cnt, inl_comm_cnt);
}



/* Write statistics to output stream */

void
write_stats(f_name, lines, code, blanks, comls, inl_comms)

char	*f_name;		       /* Current file name                   */
short	lines;			       /* Total number of lines	              */
short	code;			       /* Number of lines of code             */
short	blanks;			       /* Number of blank lines found         */
short	comls;			       /* Number of comment lines found       */
short	inl_comms;		       /* Number of in line comments found    */
{
	static short	title = FALSE; /* Flag to denote whether tile printed */

	if (!title)
	{
		printf("        Total\tCode\tBlank\tComment\tIn-line\n");
		printf("        Lines\tLines\tLines\tLines\tComments\n");
	}
	title = TRUE;
	printf("\t%5d\t%5d\t%5d\t%5d\t%5d\t", 
	       lines, 
	       code, 
	       blanks, 
	       comls, 
	       inl_comms
	      );
	if (Nbr_files > 1)
		printf("%s\n", f_name);
	else
		printf("\n");
}




void
write_summary()
{
	if (Do_totals)
	{
		printf("        ----------------------------------------\n");
		printf("\t%5d\t%5d\t%5d\t%5d\t%5d\t\n", Line_cnt, Code_cnt, Blank_cnt, Comm_cnt, Inl_comm_cnt);
		printf("        ----------------------------------------\n");
	}

	/*
	printf("\n\tRatio of code lines / all comments  = %6d : 1\n", 
	       Code_cnt / (float) (Comm_cnt + Inl_comm_cnt)
	      );
	printf("\tRatio of code lines / comment lines = %6d : 1\n", 
	       Code_cnt / (float) Comm_cnt 
	      );
	printf("\tRatio of non-blank / blank lines    = %6d : 1\n", 
	       (Line_cnt - Blank_cnt) / (float) Blank_cnt
	      );
	 */
}

