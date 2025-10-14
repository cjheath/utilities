/*
 *	Transaction processor v 0.1
 *
 *	Relations are described by an r_desc record.
 *	Attributes are described by an a_desc record.
 */
typedef enum {		/* key contents: (unique part) */
	RELATION,	/* (name), r_desc link */
	ATTRIB,		/* (name, r_desc link), a_desc link */
	KEY,		/* (flags, data, a_desc link[)], data link[)] */
	RECORD		/* (a_desc link, data link) */
}	Ktype;

#define	TPNAMS	10

typedef struct {
	tiny	k_type;		/* Key type */
	tiny	k_flags;	/* Any flags */
	link	k_rec;		/* Record indexed */
	link	k_attr;		/* Attribute within relation */
	var	k_data[TPNAMS];
}
	Key;
