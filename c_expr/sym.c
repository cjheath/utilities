/*
 *	Lexical analyzer.
 */
#include	"exp.h"

#define	mnext(match, yes, no)	((peekc = gchar()) == match \
					? (peekc = 0, (yes)) \
					: (no))
#define	alpha(c)		(   (c) >= 'A' && (c) <= 'Z' \
				 || (c) >= 'a' && (c) <= 'z' \
				 || (c) == '_' \
				)
#define	digit(c)		((c) >= '0' && (c) <= '9')

int	peeksym;		/* Pushed-back symbol */
char	symbuf[MAXSYM+1];	/* Symbol name */
int	ival;			/* Integer or constant value */

sym()
{
	register i, j, c, k, l;

	if (c = peeksym)
	{
		peeksym = 0;
		return c;
	}
 again:
	c = gchar();
	if (alpha(c))
	{
		i = 0;
		do
		{
			symbuf[i] = c;
			if (i < MAXSYM)
				i++;
			c = gchar();
		}
		while (isalpha(c) || isdigit(c));
		peekc = c;
		symbuf[i] = '\0';
		return IDENT;
	}

	if (digit(c))
	{
		/*
		 *	Read a constant.
		 */
		return CONST;
	}
	switch (c)
	{
	case '\n':	/* line++; */
	case '\t':
	case ' ':	goto again;
	case ';':	return SEMI;
	case ']':	return RBRACK;
	case '[':	return LBRACK;
	case ')':	return RPAR;
	case '(':	return LPAR;
	case '.':	return DOT;
	case ',':	return COMMA;
	case '?':	return QUEST;
	case ':':	return COLON;
	case '~':	return COMPL;
	case '-':
			c = gchar();
			if (c == '=')
				return ASMINUS;
			if (c == '-')
				return PREDEC;
			if (c == '>')
				return ARROW;
			peekc = c;
			return NEG;
	case '+':	return mnext('+', PREINC, mnext('=', ASPLUS, UNPLUS));
	case '!':	return mnext('=', NEQ, NOT);
	case '=':	return mnext('=', EQ, ASSIGN);
	case '<':	i = mnext('<', LSH, LT);
			return mnext('=', i == LT ? LEQ : ASLSH, i);
	case '>':	i = mnext('>', RSH, GT);
			return mnext('=', i == GT ? GEQ : ASRSH, i);
	case '&':	return mnext('=', ASAND, mnext('&', LAND, ADDRESS));
	case '*':	return mnext('=', ASMUL, STAR);
	case '/':	return mnext('=', ASDIV, DIV);
	case '%':	return mnext('=', ASMOD, MOD);
	case '|':	return mnext('=', ASOR, mnext('|', LOR, OR));
	case '^':	return mnext('=', ASXOR, XOR);
	default:
			printf("Illegal char %03o\n", c);
			return EOF;
	}
}
