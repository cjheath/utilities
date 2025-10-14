/*
 * $Id$
 * File Tree Walk.
 * Codes for the third argument to the user-supplied function
 * which is passed as the second argument to ftw
 */
#if	!defined(_FTW_H)
#define _FTW_H

#ifdef __cplusplus
extern "C" {
#endif

#define	FTW_F	0	/* file */
#define	FTW_D	1	/* directory */
#define	FTW_DNR	2	/* directory without read permission */
#define	FTW_NS	3	/* unknown type, stat failed */

#if defined(__STDC__) || defined(__cplusplus)
extern int	ftw(char *, int(*)(), int);
#  else /* __STDC__ || __cplusplus */
extern int	ftw();
#  endif /* __STDC__ || __cplusplus */

#ifdef __cplusplus
}
#endif

#endif  /* _FTW_H */
