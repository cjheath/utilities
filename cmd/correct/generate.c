/*
 *	Generate all words that will match dictionary.
 *	Input must be shrunk.
 */
static char *rcsid = "$Header: generate.c,v 1.1 87/04/06 16:09:42 cjh Exp $";

char	buf[80];

#define	last(s)		((s)[strlen(s)-1])	/* Last char of string */

main()
{
	register char	*cp;

	while (gets(buf))
	{
		if (cp = strchr(buf, '/'))
		{
			*cp = '\0';
			generate(buf, cp+1);
		}
		else
			puts(buf);
	}
}

/*
 *	Options:
 *	V -  ive
 *	N -  ion, tion, en
 *	X -  ions, ications, ens
 *	H -  th, ieth
 *	Y -  ly
 *	G -  ing
 *	J -  ings
 *	D -  ed
 *	T -  est
 *	R -  er
 *	Z -  ers
 *	S -  s, es, ies
 *	P -  ness, iness
 *	M -  's
 */
generate(word, options)
char	*word, *options;
{
	puts(word);

	while (*options) switch (*options++)
	{
	case 'V':
		substitute(word, "E", "IVE")
		||
		substitute(word, "", "IVE");
		break;

	case 'N':
		substitute(word, "E", "ION")
		||
		substitute(word, "Y", "ICATION")
		||
		substitute(word, "", "EN");
		break;

	case 'X':
		substitute(word, "E", "IONS")
		||
		substitute(word, "Y", "ICATIONS")
		||
		substitute(word, "", "ENS");
		break;

	case 'H':
		substitute(word, "Y", "IETH")
		||
		substitute(word, "", "TH");
		break;

	case 'Y':
		substitute(word, "", "LY");
		break;

	case 'G':			/* -E+ING */
		substitute(word, "E", "ING")
		||
		substitute(word, "", "ING");
		break;

	case 'J':
		substitute(word, "E", "INGS")
		||
		substitute(word, "", "INGS");
		break;

	case 'D':			/* -E+ED */
		substitute(word, "E", "ED")
		||
		substitute(word, "!Y", "!IED")
		||
		substitute(word, "EY", "EYED")
		||
		substitute(word, "", "ED");
		break;

	case 'T':
		substitute(word, "E", "EST")
		||
		substitute(word, "!Y", "!IEST")
		||
		substitute(word, "EY", "EYEST")
		||
		substitute(word, "", "EST");
		break;

	case 'R':
		substitute(word, "E", "ER")
		||
		substitute(word, "!Y", "!IER")
		||
		substitute(word, "EY", "EYER")
		||
		substitute(word, "", "ER");
		break;

	case 'Z':
		substitute(word, "E", "ERS")
		||
		substitute(word, "!Y", "!IERS")
		||
		substitute(word, "EY", "EYERS")
		||
		substitute(word, "", "ERS");
		break;

	case 'S':
		substitute(word, "!Y", "!IES")
		||
		(strchr("SXZH", last(word)) && substitute(word, "", "ES"))
		||
		substitute(word, "", "S");
		break;

	case 'P':
		substitute(word, "!Y", "!INESS")
		||
		substitute(word, "", "NESS");
		break;

	case 'M':
		substitute(word, "", "'S");
		break;
	}
}

substitute(word, suffix, replace)
register char	*word, *suffix, *replace;
{
	register	where;
	register	cons = 0;
	char		new[80];
	
	if (*suffix == '!')
	{
		cons = 1;
		suffix++;
		replace++;
	}

	where = strlen(word)-strlen(suffix);
	if (where < 1)
		return 0;	/* Shouldn't happen */

	if (strcmp(word+where, suffix) == 0)
	{
		if (cons && strchr("AEIOU", word[where-1]) != 0)
			return 0;	/* Char before is a vowel */

		strcpy(new, word);
		strcpy(new+where, replace);
		puts(new);
		return 1;
	}
	return 0;
}
