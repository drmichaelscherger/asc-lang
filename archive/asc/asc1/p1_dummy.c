#include "stdarg.h"
#include "stdio.h"
#include "ctype.h"
#include "string.h"
#include "alloc.h"
#include "p1_common.h"
#include "p1_parser.h"
#include "p1_scanner.h"
#include "errno.h"

#ifdef _WIN32
#include "dos.h"
#endif


aceid()
{

printf("In aceid, %d token_buf=%s\n",linenum,token_buf);
	  return FAIL;
}
aceident(int *result_index, int *table)
{ 

printf("In aceident, %d token_buf=%s\n",linenum,token_buf);
  return FAIL;
}

if_row_name(int index, int *table)
{
  *table = 0;
  if(symbol_table[index].toktype == T_ACE)
	  printf("In aceident, at line %d token_buf=%s\n",linenum,token_buf);
  return FAIL;
}

more_rowident(int a, int *b, int *c, int *d)
{
  printf("In more_rowident at %d\n",linenum);
  return FAIL;
}

rowcolident(int a, int *b, int *c, int d, int *e)
{
  printf("In rowcolident at %d\n",linenum);
  return FAIL;
}

more_tabident(int arg1_index, int *result_index,
	      int *result_offset, int *table)
{
  printf("In more_tabident at %d\n",linenum);
  return FAIL;
}

/* to32
int *farcalloc(length, size)
int length, size;
{
   return farcalloc(length,size);
}
*/
