/*
 *	Transaction processor
 *	Remove a relation
 */
#define	EXTERN	extern
#include	"unibase.h"
#include	"tp.h"

tp_kill(dir,rel)
char	*dir, *rel;
{
	char		*rname;

	rname = mkfname(rel,dir,"");
	if (unlink(rname) < 0)
		return 0;
	free(rname);
	rname = mkfname(rel,dir,".lnk");
	unlink(rname);
	free(rname);
	rname = mkfname(rel,dir,".dta");
	unlink(rname);
	free(rname);
	rname = mkfname(rel,dir,".bt");
	unlink(rname);
	free(rname);
	return 1;
}
