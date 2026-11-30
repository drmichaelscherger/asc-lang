#include "stdarg.h"
#include "stdio.h"
#include "ctype.h"
#include "string.h"

#include "p2_symtab.h"

char *index_ss(char *pnt, char *char1)
{ 
	/* local variables */
	char *i;
	char *result;
	int j;
	int length;

	/* initialize local varibles */
	i = NULL;
	result = NULL;
	j = 0;
	length = strlen(pnt);
//   printf("In index, length=%d, pnt=%s\n",length,pnt);
//	for(i=pnt; *i != '\0' , j++ < length; i++) 020505
	for(i=pnt; *i != 0 , j++ < length; i++) 
	{
		//printf("In index, j=%d, i=%c, char1=%c\n", j,*i,*char1);
		if(*i == *char1)
/*        {result = ++i; */
        {
			result = i;
			break;
		}
    }
	return (result);
}

