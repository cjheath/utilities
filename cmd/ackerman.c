/* Ackerman's function - evaluate Ack(4, 1)
mindless boggling of the 840 in recursion */

int
ack(m, n)
int m, n;
{
	if (m == 0)
		return n+1;
	else if (n == 0)
		return(ack(m-1, 1));
	return ack(m-1, ack(m, n-1)); 
}

main()
{
	printf("\n\tAckerman's function, evaluated for Ack(4, 1)\n\n");
	printf("Ack(4, 1) = %d\n(end of program)\n", ack(4, 1));
}

