char	*malloc(), *strrchr();

char *
mkfname(name,dir,suffix)
char	*name,*dir,*suffix;
{
	register char *p,*q,*s,*n,*e;

	n = q = malloc(strlen(name)+strlen(dir)+strlen(suffix)+1);
	p = strrchr(s = name,'/');
	if (p++)			/* Copy in head of pathname */
		while (s < p)
			*q++ = *s++;
	else
		p = name;
	if (dir && *dir) {
		s = dir;
		while (*q = *s++)		/* Copy in subdirectory */
			q++;
		*q++ = '/';
	}
	e = 0;
	if (*p) {
		if (suffix && *suffix == '.' && (e = strrchr(p+1,'.')))
			*e = '\0';		/* Remove old suffix */
		while (*q = *p++)		/* Copy in rest of name */
			q++;
	}
	if ((s = suffix) && *s)
		while (*q++ = *s++);		/* Add in suffix */
	if (e)
		*e = '.';                       /* Restore name passed */
	return n;
}
