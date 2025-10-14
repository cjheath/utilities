/*
 *	Definitions for expression parser table.
 */
#define	RASSOC	0x040
#define	UNARY	0x080
#define	MATCH1	0x100
#define	MATCH2	0x200
#define	PREFIX	0x400
#define	POSTFIX	0x800
#define	pri(o)	(ptab[(o)]&0x3F)
#define	unary(o) (ptab[(o)]&UNARY)
#define	rassoc(o) (ptab[(o)]&RASSOC)
#define	match1(o) (ptab[(o)]&MATCH1)
#define	match2(o) (ptab[(o)]&MATCH2)

#define RBRACK	1
#define RPAR	2
#define COMMA	3
#define ASPLUS	4
#define ASMINUS	5
#define ASMUL	6
#define ASDIV	7
#define ASMOD	8
#define ASLSH	9
#define ASRSH	10
#define ASAND	11
#define ASOR	12
#define ASXOR	13
#define ASSIGN	14
#define QUEST	15
#define COLON	16
#define LOR	17
#define LAND	18
#define OR	19
#define XOR	20
#define ADDRESS	21
#define AND	22
#define EQ	23
#define NEQ	24
#define LEQ	25
#define LT	26
#define GEQ	27
#define GT	28
#define LSH	29
#define RSH	30
#define UNPLUS	31
#define PLUS	32
#define NEG	33
#define MINUS	34
#define STAR	35
#define MUL	36
#define DIV	37
#define MOD	38
#define CAST	39
#define PREINC	40
#define POSTINC	41
#define PREDEC	42
#define POSTDEC	43
#define NOT	44
#define	U_44	45
#define COMPL	46
#define	U_46	47
#define SIZEOF	48
#define LBRACK	49
#define ARREF	50
#define DOT	51
#define ARROW	52
#define LPAR	53
#define CALL	54

#define	MAXOPN	54		/* Maximum operation */

#define	IDENT	55
#define	CONST	56

#define	MAXOPND	56		/* Maximum operand */

#define	EOX	57		/* End of expression symbols */
#define	SEMI	58

/*
 *	Other parameters.
 */
#define	SYMSIZE	12

extern	int	syms[];		/* ? */
extern	char	*names[];	/* ? */
extern	int	ptab[];		/* Priority table */
extern	int	peeksym;	/* Pushed-back symbol */
extern	char	symbuf[MAXSYM+1]; /* Symbol name */
extern	int	ival;		/* Integer or constant value */
