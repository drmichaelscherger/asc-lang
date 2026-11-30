//******************************************
//
// includes and defines
//
//******************************************
#include <iostream>
#include <strstream>
#include <fstream>
#include <cstdlib>
#include <string>
#include <mpi.h>
#include <net.h>

using namespace std;

//******************************************
//
// function prototypes 
//
//******************************************
void do_is( string filespec, int cmcount );
int get_node_count();


//******************************************
//
// main function 
//
//******************************************
int main( int argc, char *argv[] )
{
	// local variables
	int ii;
	int rank;
	int size;
	int cmcount;
	string progname;

	// initialize local variables
	rank = 0;
	size = 0;
	ii = 0;
	cmcount = 0;
	progname = "";

	// initialize MPI Environment
	MPI_Init( &argc, &argv );

	// get the size and local rank
	MPI_Comm_rank( MPI_COMM_WORLD, &rank );
	MPI_Comm_size( MPI_COMM_WORLD, &size );

	if( rank == 0 )
	{
		if( argc != 3 )
			cout << "Wrong Number of arguments" << endl;
		else
		{
			progname = argv[1];
			cmcount = atoi( argv[2] );
			do_is( progname, cmcount );
		}
	}

	// shut down MPI Environment
	MPI_Finalize();

	// return to calling environment
	return( 0 );
}


//******************************************
//
// instruction stream function 
//
//******************************************
void do_is( string filespec, int cmcount )
{
	// local variables 
	int rank;
	int size;
	int ii;
	ifstream inputfile;
	string line;
	string iobfilespec;
	int *spawnerrors;
	char *cmdv[2];
	MPI_Comm comm_ISCM;

	// initialize local variables
	rank = 0;
	size = 0;
	ii = 0;
	line = "";
	iobfilespec = "";
	cmdv[0] = "-e";
	cmdv[1] = NULL;

	// get size and rank
	MPI_Comm_size( MPI_COMM_WORLD, &size );
	MPI_Comm_rank( MPI_COMM_WORLD, &rank );


	// create error array for spawned processes
	spawnerrors = (int *) malloc( cmcount * sizeof( int ));

	MPI_Comm_spawn( "asc2", cmdv, cmcount, MPI_INFO_NULL, 0, MPI_COMM_WORLD, &comm_ISCM, spawnerrors );

	// create IOB input filespec
	iobfilespec = filespec;
	iobfilespec += ".iob";

	// open file 
	inputfile.open( iobfilespec.c_str(), ios::in );

	// main loop...read lines until EOF and send to slaves
	while( getline( inputfile, line ))
    {
		for( ii=0; ii<cmcount; ii++ )
			MPI_Send( (char*)line.c_str(), line.length()+1, MPI_CHAR, ii, 0, comm_ISCM );
    }

	// close input file
	inputfile.close();
	cout << "Instruction Stream " << rank << " Finished!" << endl;
}


//******************************************
//
// Get number of LAM Nodes function 
//
//******************************************
int get_node_count()
{
	return( getnall() );  // note this is the total number of nodes in the system
}

