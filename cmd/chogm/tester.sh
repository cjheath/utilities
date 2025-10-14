
# the first 2 lines give errors, legally, chmod doesn't do anything with that
# sort of argument.
for mode in	NEW -w,u+w a-s a+s \
		NEW a=s \
		NEW 664 u=r 4602 go= +r -w \
			ug+s ug=rw,o=r a=r a+w,o-w a+x o=x
do
	echo ======= $mode
	if [ "$mode" = NEW ]
	then
		/bin/rm -f file1 file1
		touch file1 file2
		continue
	fi

	chmod $mode file1
	set -- `ll file1`
	chmod_mode=$1

	chogm $mode file2
	set -- `ll file2`
	chogm_mode=$1

	if [ "$chogm_mode" != "$chmod_mode" ]
	then
		echo "BROKEN: chmod $mode gave: $chmod_mode"
		echo "        chogm $mode gave: $chogm_mode"
		/bin/rm -f file1 file2; touch file1 file2
	else
		echo "        $chogm_mode"
	fi
done

rm -f file1 file2
