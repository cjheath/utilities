%{
	/*
	 *	Lex source for getting words, avoiding formatting type things
	 *	and trying not to confuse quotes with apostrophes.
	 */

#undef	input()
#undef	output()
#undef	unput()

int	quotes = 0;
%}

%%
\\[a-zA-Z][a-zA-Z0-9]*			return TEX_str.
[a-zA-Z]+|[a-zA-Z]+['-][a-zA-Z]+	return word;
"''"					{ quotes = quotes ? 0 : 2; }
"``"					quotes = 2;
"'"					{ quotes = quotes ? 0 : 1; }
"`"					quotes = 1;
"^\..."					Nroff macro.
\\(..					Nroff register reference.
.					Some single char
\n
