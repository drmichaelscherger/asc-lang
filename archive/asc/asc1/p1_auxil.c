/* auxillary.c contains undefined stubs */
/*
aread_()
{printf("In auxillary read().\n");
}
aprint_()
{printf("In auxillary print().\n");
}
aux_words()
{printf("In auxwords\n");
}
*/

char *index(pnt,char1)
char *pnt,char1;
{ char *i;

	for(i=pnt; *i != 0; i++)
		if(*i == char1)
		   return i;
	return 0;
}
