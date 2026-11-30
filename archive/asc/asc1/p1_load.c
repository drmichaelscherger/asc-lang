/* 910415 P1_LOAD.C */

#include "stdarg.h"
#include "stdio.h"
#include "ctype.h"
#include "string.h"
#include "alloc.h"
#include "p1_common.h"
#include "p1_parser.h"
#include "p1_scanner.h"
#include "stdio.h"

#define IO_SIZE_BIN     8   /* The number of bits needed to make an */
#define IO_SIZE_HEX    16   /* 8 char or 32 bit output               */
#define IO_SIZE_OCT    15   /* must be less than host word size */
#define IO_SIZE_CHAR   16   /* 4 char per 32 bits */
#define IO_SIZE_LOGICAL 8
#define IO_SIZE_CARD   16
#define IO_SIZE_INT    16
#define IO_SIZE_LONGINT 16
#define IO_SIZE_REAL   16   /* must be less than host word size */

char *off_exp1();
char *off_exp2();
char *off_exp3();
char *off_exp4();
char *off_exp5();
char *off_exp6();

/*  This routine parses statements of the form:

  load ("file","ext");

*/

int load_()
{ 
	/* local variables */
	int return_value;
/*	int as_index,cnt,sc_temp_dx,sc_temp2_dx,zero_dx,one_dx;
	int buf_index,sc_count_dx,id_index,id_offset;
	int buf_offset,as_offset;
	int noofp, bufsz_dx;
	int j,a_words,a_width,bit_dx,new_off_dx,out_bits,out_bits_dx;
	char strbuf[MAX_NO_OUT*(MAX_ID_SIZE+1)],offset[10],c_noofp[10];
	char *loop_label, *exit_label, *noerr_label, *endif_label;
	int aux_cnt;
	int save_id_offset;
	int int_off;
	int obuf_index,obuf_offset;
*/
	int outbf_sz; /* variable for parameter OUTBF_SIZE, for staran 6144 */

	
	/* initialize local variables */
	return_value = 0;
	outbf_sz = 0;
	
	
	if(debug == 2) 
		printf("In load() ...\n");

	outbf_sz = OUTBF_SIZE;


	return_value=SUCCESS;

	return( return_value );
}
