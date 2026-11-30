#include <mpi.h>
#include <masc_minval.h>
#include <stdio.h>

int MASC_int_minval( int *dest, int *src )
{
	/* local varibles */
	int retval;
	int rank;
	int size;
	MPI_Group group_minval;
	MPI_Group group_world;
	MPI_Comm comm_minval;
	MPI_Comm comm_world;

	int rootrank = 0;

	retval = 0;

	MPI_Comm_size( MPI_COMM_WORLD, &size );
	MPI_Comm_rank( MPI_COMM_WORLD, &rank );

	comm_world = MPI_COMM_WORLD;
	MPI_Comm_group( comm_world, &group_world );
	MPI_Group_excl( group_world, 1, &rootrank, &group_minval );
	MPI_Comm_create( comm_world, group_minval, &comm_minval );



	if( rank != 0 )
	{
		printf( ">>>>>>>%d of %d<<<<<<<%d  %d\n", rank, size, *src, *dest );
		MPI_Allreduce( src, dest, 1, MPI_INT, MPI_MIN, comm_minval );
		printf( "<<<<<<<%d of %d>>>>>>>%d  %d\n", rank, size, *src, *dest );
	}


/*	
	MPI_Comm_free( &comm_minval );
	MPI_Group_free( &group_minval );
	MPI_Group_free( &group_world );

*/
	return( retval );
	
}
