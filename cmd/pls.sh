: ! /bin/sh
# pls
#	Usage: pls [path] ...
#
#	path ls - list owners and groups for all directories in path
#
#				... brian 17 Jul 84

case $# in
0)	set -$- `pwd`
	;;
1)	;;
*)	lots=lots
	#echo 'Usage: pls [path]' 1>&2
	#exit 1
	;;
esac

case x$1 in
x.)	set -$- `pwd`; lots=lots ;;
esac

fred="$@"
for path in $fred
do
	IFS='/ '
	set -$- $path
	IFS=' '
	dirs=
	tdir=
	for dir
	do
		tdir="$tdir/$dir"
		dirs="$dirs $tdir"
	done
	case x$lots in
	xlots)	eval $cmd echo ----- $path
		cmd="echo '' ;"
		;;
	esac
	ls -ldg $dirs
done
