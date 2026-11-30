/* p2_main.c 910415 */

#include "stdarg.h"
#include "stdio.h"
#include "ctype.h"
#include "string.h"
#include "p2_symtab.h"
#include "em_common.h"
#include "p2_common.h"
#include "p2_header.h"
#include "p2_parser.h"
#include "p2_prototypes.h"

#define BOAM 0   /* beginning of array memory - allow space for system stuff */
int em_debug_1,em_debug_2,em_debug_3,em_debug_4,em_debug_5,em_debug;

/* Replaced  '0' with '\0'   020505 
   But ' ' with '\ ' causes warnings */
// em_stop is disabled, so that *.std file may not match *.tst 

/* ===========================================================================

   function name: main
   input	       : argc		- number of command line arguments
		            argv		- array of character pointers to arguments
   output	    : ---
   return value : exit_value	- 0, if no errors
				                  - 1, otherwise

   global vars  : input_fp	- intermediate object file descriptor
		            output_fp	- assembly language listing file descriptor

   description	 : This function is the driver for an assembly code generator
		            program. The program converts a SIMD intermediate code
	  	            into either STARAN-E or ASPRO assembly language. If no
		            errors are detected, 0 is returned; otherwise 1 is returned.
		            (These values were chosen to be consistent with the UNIX
		            standard return values.)

=========================================================================== */
/* NOTE this main program is set up to run the testfile if no parameters are 
   input.  May be confusing for novice users that don't put in the correct
   values, but should be OK otherwise  */

char testfile[] = "c:\\asc\\asc\\suites\\asc\\suite.iob";  //vc_test
char tbuffer[100];
int main( int argc, char *argv[] )
{  
	/* local variables */
	int i;
	int exit_value;	       /* value returned by main program */
	char *make_filename();   /* routine to make a new file name */
	char *inputfile;	       /* pointer to input file name */
/* char *scalarfile;          in p2_header.h               */

	int rank;
	int size;

	/* initialize local variables */
	i = 0;
	exit_value = 0;
	inputfile = NULL;

	/* initialize global varibles */
	em_debug = 0;
	em_debug_1 = 0;
	em_debug_2 = 0;
	em_debug_3 = 0;
	em_debug_4 = 0;
	em_debug_5 = 0;
   
	/* seed the random number generator */
	srand(time(NULL)); 

	/* initialize MPI environment */
	MPI_Init( &argc, &argv );
	MPI_Comm_size( MPI_COMM_WORLD, &mpi_size );
	MPI_Comm_rank( MPI_COMM_WORLD, &mpi_rank );
	MPI_Comm_get_parent( &mpi_comm_parent_IS );
	MPI_Comm_remote_size( mpi_comm_parent_IS, &mpi_remote_size );

	table_parse = FALSE;
	bitslice = BOAM;
	if(table_parse == FALSE)
		printf("-- Pass 2 ");

	/* check for options */
	// argc == 1 is for vc_debug, must be first to short cut argv[1] access
	if ( (argc == 1) || (strcmp (argv[1], "-e") >= 0))
	{
		code_type = EMULATE;
		// argc == 1 when vc_debug, test must be first to short cut argv[1] access
		if((argc == 3) && (strlen(argv[1])>2))
		{
			em_debug=0; 
			em_debug_1=0; 
			em_debug_2=0;
			em_debug_3=0;
			em_debug_4=0; 
			em_debug_5=0;
		    em_debug = atoi(argv[1]+2);
		}
		else if (argc == 1)
			// vc_test debugging option
			em_debug = 1;  //dump on BOS

		if(table_parse == FALSE)
			printf("(020505) e option  --\n");
		flag = 12345;

		for(i=0; i<NOOFSTK; i++)
			quads_stk[i] = (qspnt *)em_alloc((unsigned long)Q_STACK_SIZE/NOOFSTK,(unsigned long)sizeof(qspnt));

		/* int pa_mem[NOOFW][PA_MEM_SIZE]; */
		//	 flabel = em_alloc((unsigned long)SYMTAB_SIZE+2,((unsigned long)sizeof(labelpnt)));
		fstatus = em_alloc((unsigned long)SYMTAB_SIZE+2,((unsigned long)sizeof(int)));
		fmode1 = em_alloc((unsigned long)SYMTAB_SIZE+2,((unsigned long)sizeof(int)));
		fmode2 = em_alloc((unsigned long)SYMTAB_SIZE+2,((unsigned long)sizeof(int)));
		faddress = em_alloc((unsigned long)SYMTAB_SIZE+2,((unsigned long)sizeof(int)));
		fwidth = em_alloc((unsigned long)SYMTAB_SIZE+2,((unsigned long)sizeof(int)));
		fsignif = em_alloc((unsigned long)SYMTAB_SIZE+2,((unsigned long)sizeof(int)));
		fexpt = em_alloc((unsigned long)SYMTAB_SIZE+2,((unsigned long)sizeof(int)));
		fcount = em_alloc((unsigned long)SYMTAB_SIZE+2,((unsigned long)sizeof(int)));
		fvalue = (float *) em_alloc((unsigned long)SYMTAB_SIZE+2,((unsigned long)sizeof(float)));
		ftemp = em_alloc((unsigned long)SYMTAB_SIZE+2,((unsigned long)sizeof(int)));
		//	 fshape = (char *) em_alloc((unsigned long)SYMTAB_SIZE+2,((unsigned long)sizeof(int)));
		fatabnum = em_alloc((unsigned long)SYMTAB_SIZE+2,((unsigned long)sizeof(int)));
		init_symtab();
 
		exit_value=em_commands();
		if(sc_mem[get_add("PERFORM")])
		{
			printf("%d parallel instructions executed\n",sc_mem[get_add("PA_PERFORM")]);
			printf("%d scalar instructions executed\n",sc_mem[get_add("SC_PERFORM")]);
		}

		if(em_debug > 0) 
			printf("Returning from em_commands();\n");
/* 		fclose(input_fp); */
		em_exit(exit_value);
	}
	else
	{
		printf("ERROR - unrecognized option %s\n",argv[1]);
		em_exit(1); 
	}

	/* finalize MPI environement */
	MPI_Finalize();

	/* return to calling environment */
	return( 0 );
}

/* ============================================================================

   function name: make_filename
   input	       : base		- name of file containing base name of new file
			    suffix	- suffix of new file name
   output	    : ---
   return value : new_file_name - pointer to new file name

   global vars  : ---

   description	 : This routine constructs a file name from a given file name
		            by removing the suffix, if any, and replacing it with a
		            different suffix. A pointer is returned to the new file name.

============================================================================ */

char *make_filename (base, suffix)
char *base, *suffix;
{
   char *loc;			      /* location of '.' in base name */
   char *new_file_name;		/* pointer to new file name */

   new_file_name = (char *)em_malloc (strlen (base) + strlen (suffix) + 1);
   strcpy (new_file_name, base);
   loc = index_ss (new_file_name, ".");

   if (loc != NULL)
      strcpy (loc, suffix);
   else
      strcat (new_file_name, suffix);

   return(new_file_name);
}


/* ***************************************************

performance monitor routines

   *************************************************** */


void inc_pa_perform(int cnt)
{
  if(sc_mem[get_add("PERFORM")])
	  sc_mem[get_add("PA_PERFORM")] = sc_mem[get_add("PA_PERFORM")] + cnt;
}


void inc_sc_perform(int cnt)
{
  if(sc_mem[get_add("PERFORM")])
	  sc_mem[get_add("SC_PERFORM")] = sc_mem[get_add("SC_PERFORM")] + cnt;
}
