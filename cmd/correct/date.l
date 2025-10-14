%{
	/*
	 *	Lex source for a program that scans text for dates and times.
	 */
%}
%e 4000
%p 8000
%k 4000
%a 9000
%o 12000

%{
#undef	input()
#undef	output()
#undef	unput()
%}

S [ 	\n]
PSep [- ]
D [0-9]
EW /[^a-zA-Z0-9]
Num ({D}+)
Ord ({D}*([0-9]|1st|2nd|3rd|[04-9]th|11th|12th|13th))

	/*
	 *	Month definitions.
	 */
SM (J[Aa][Nn]|F[Ee][Bb]|M[Aa][Rr]|A[Pp][Rr]|M[Aa][Yy]|J[Uu][Nn]|J[Uu][Ll]|A[Uu][Gg]|S[Ee][Pp][Tt]?|O[Cc][Tt]|N[Oo][Vv]|D[Ee][Cc])
LM (J[Aa][Nn][Uu][Aa][Rr][Yy]|F[Ee][Bb][Rr][Uu][Aa][Rr][Yy]|M[Aa][Rr][Cc][Hh]|A[Pp][Rr][Ii][Ll]|M[Aa][Yy]|J[Uu][Nn][Ee]|J[Uu][Ll][Yy]|A[Uu][Gg][Uu][Ss][Tt]|S[Ee][Pp][Tt][Ee][Mm][Bb][Ee][Rr]|O[Cc][Tt][Oo][Bb][Ee][Rr]|N[Oo][Vv][Ee][Mm][Bb][Ee][Rr]|D[Ee][Cc][Ee][Mm][Bb][Ee][Rr])
Month ({SM}|{LM})

	/*
	 *	Day of week definitions.
	 */
SD (S[Uu][Nn]|M[Oo][Nn]|T[Uu][Ee]|W[Ee][Dd]|T[Hh][Uu]|F[Rr][Ii]|S[Aa][Tt])
LD (S[Uu][Nn][Dd][Aa][Yy]|M[Oo][Nn][Dd][Aa][Yy]|T[Uu][Ee][Ss][Dd][Aa][Yy]|W[Ee][Dd][Nn][Ee][Ss][Dd][Aa][Yy]|T[Hh][Uu][Rr][Ss][Dd][Aa][Yy]|F[Rr][Ii][Dd][Aa][Yy]|S[Aa][Tt][Uu][Rr][Dd][Aa][Yy])
Day ({SD}|{LD})

	/*
	 *	Other useful definitions.
	 */
SLYear (({D}{2}){1,2})
Date ({D}{1,2}[-/]({D}{1,2}|{SM})([-/]{SLYear})?)

Time ({D}{1,2}(:{Num}){1,2}({S}*[Aa]\.?[Mm]\.?|{S}*[Pp]\.?[Mm]\.?)?)

Year 1[789]{D}{D}

TZ ([A-Z]{3})

TimeTZ ({S}+{Time}({S}+{TZ})?)

TimeRng ({Time}(({S}+[Tt][Oo]{S}+|{S}*-{S}*){Time})?)

LongDate ({Day}[,]?{S}+)?({Ord}{S}+)?{Month}({S}+{Ord})?({S}+{TimeRng})?({S}+{TZ})?([,]?{S}+{SLYear})?
%%

({Date}|{LongDate}){EW}				print("date", yytext);

{Day}{EW}					print("day", yytext);

{Month}{EW}					print("month", yytext);

{Year}{EW}					print("year", yytext);

(\({D}{2,}\){PSep}?)?{D}{6,}			|
(\({D}{2,}\){PSep}?)?{D}{2,}({PSep}{D}{4,})+	|
(\({D}{2,}\){PSep}?)?{D}{3,}({PSep}{D}{3,})*	{
						return 1;
						print("phone", yytext);
						}

{TimeRng}					{
						return 1;
						print("time range", yytext);
						}

{Time}						{
						return 1;
						print("time", yytext);
						}

[ 	.,;!?/]					return 1;
.						return 1;
\n						return 1;

%%

