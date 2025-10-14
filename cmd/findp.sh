#!/bin/sh
#$Header: /Users/cjh/src/dormant/cmd/RCS/findp.sh,v 1.1 1987/03/18 11:42:12 cjh Exp $
#
#	Findp script
#	For all files specified, finds where they occur in your PATH.
#	Files must be executable to be found.
#
#	Author: Clifford Heath, Hewlett Packard Australian Software Operation.
#		(uucp, mail: [hpfcla!]hpausla!cjh, ACSnet: cjh@hpausla.oz)
#

files="$*"
echofile=:
if [ x$# != x1 ]
then
	echofile=echo
fi

IFS=:
set -- $PATH
IFS='	 '

for file in $files
do
	$echofile "$file: \\c"

	for dir
	do
		if [ -r $dir/$file -o -w $dir/$file -o -x $dir/$file ]
		then
			echo $dir/$file" \\c"
		fi
	done
	echo
done
