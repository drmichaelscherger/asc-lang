#include <mpi.h>
#include "masc_quads.h"
#include <stdio.h>
#include "em_common.h"

int MASCQUAD_int_minval( int *dest, int *src )
{
	/* local varibles */
	int retval;

	printf( ">>>>>>>%d of %d<<<<<<<%d  %d\n", mpi_rank, mpi_size, *src, *dest );
	MPI_Allreduce( src, dest, 1, MPI_INT, MPI_MIN, MPI_COMM_WORLD );
	printf( "<<<<<<<%d of %d>>>>>>>%d  %d\n", mpi_rank, mpi_size, *src, *dest );

	return( retval );
}


int MASCQUAD_int_maxval( int *dest, int *src )
{
	/* local varibles */
	int retval;

	printf( ">>>>>>>%d of %d<<<<<<<%d  %d\n", mpi_rank, mpi_size, *src, *dest );
	MPI_Allreduce( src, dest, 1, MPI_INT, MPI_MAX, MPI_COMM_WORLD );
	printf( "<<<<<<<%d of %d>>>>>>>%d  %d\n", mpi_rank, mpi_size, *src, *dest );

	return( retval );
}


int MASCQUAD_int_count( int *dest, int *src )
{
	/* local varibles */
	int retval;

	printf( ">>>>>>>%d of %d<<<<<<<%d  %d\n", mpi_rank, mpi_size, *src, *dest );
	MPI_Allreduce( src, dest, 1, MPI_INT, MPI_SUM, MPI_COMM_WORLD );
	printf( "<<<<<<<%d of %d>>>>>>>%d  %d\n", mpi_rank, mpi_size, *src, *dest );

	return( retval );

}