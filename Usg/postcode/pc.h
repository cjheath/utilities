/*
 *	Postcode indexing system.
 *	This is set up to handle Australian postal codes and probably
 *	isn't applicable to any other country.  You're also hosed if
 *	longs aren't 4 bytes and shorts 2, or you're not using ASCII.
 *
 *	Author: Clifford Heath, 1983.
 *	This program is hereby released into the public domain.
 *
 *	File consists of index (fi) and data (fd) files, and a name index file.
 *
 *	The postcode index file uses digital searching, using 2 digits
 *	in base 100.  The first part of the file is 100 bytes long, and
 *	is indexed by the first (base 100) digit of postcode.  It gives
 *	a number 1-100 which says which of table to use for the next
 *	digit.  Each such table is an array of 100 file addresses in the
 *	postcode file where the entry for the first place having the
 *	corresponding postcode is.  This system results in a small index
 *	file due to the clustering of postcodes.
 *
 *	The data file is a heap of entries, containing a four byte
 *	binary number and the string giving the name of the place.
 *	It is sorted by place name, and the end of the name string
 *	is indicated by the 8th bit being set.
 *	The four bytes contain (high order) 13 bits giving the postcode,
 *	and 19 bits giving the file address of another place
 *	of the same postcode, or all 1's for end of list.
 */
EXTERN	int	fi, fd;
EXTERN	char	*PCFILE;
EXTERN	char	*PCNAMEI;
EXTERN	char	*PCINDEX;

long	pclist();
long	pcget();
long	pcnext();
long	pcaddrec();
