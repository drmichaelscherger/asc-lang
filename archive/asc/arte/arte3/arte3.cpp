#include <iostream>
#include <strstream>
#include <fstream>
#include <cstdlib>
#include <string>
#include <stringutil.h>
#include <mpi.h>
#include <masc_minval.h>

using namespace std;

void do_is( string filespec );
void do_cell();

int main( int argc, char *argv[] )
{
  // local variables
  int ii;
  int rank;
  int size;

  // initialize local variables
  rank = 0;
  size = 0;

  // initialize MPI Environment
  MPI_Init( &argc, &argv );

  // get the size and local rank
  MPI_Comm_rank( MPI_COMM_WORLD, &rank );
  MPI_Comm_size( MPI_COMM_WORLD, &size );

  if( rank == 0 )
    do_is( argv[1] );
  /*
  else
    do_cell();
  */

  // shut down MPI Environment
  MPI_Finalize();

  // return to calling environment
  return( 0 );
}


void do_is( string filespec )
{
  int rank;
  int size;
  ifstream inputfile;
  string line;
  string iobfilespec;
  int ii;

  MPI_Comm_size( MPI_COMM_WORLD, &size );
  MPI_Comm_rank( MPI_COMM_WORLD, &rank );

  //  for( ii=1; ii<size; ii++ )
  //    MPI_Send( (char*)filespec.c_str(), filespec.length()+1, MPI_CHAR, ii, 0, MPI_COMM_WORLD );

  iobfilespec = filespec;
  iobfilespec += ".iob";

  inputfile.open( iobfilespec.c_str(), ios::in );
	
	string token, temp;
	int x;
	while( getline( inputfile, line ))
    {
//cout << line << endl;
		for( ii=1; ii<size; ii++ )
		{
			MPI_Send( (char*)line.c_str(), line.length()+1, MPI_CHAR, ii, 0, MPI_COMM_WORLD );
		}

		temp = line;
		token = Token( temp );
		if( token == "minval" )
		{
//			cout << "HELLO" << endl;
			MASC_int_minval( &x, &x );
		}

    }

  inputfile.close();
  
//    for( ii=1; ii<size; ii++ )
//      MPI_Send( (char*)"EXECUTE", sizeof( "EXECUTE" )+1, MPI_CHAR, ii, 0, MPI_COMM_WORLD );
  cout << "Instruction Stream Finished" << endl;
}


void do_cell()
{
  // local variables
  int rank;
  int size;
  ofstream outputfile;
  char buffer[1024];
  string filespec;
  string iobfilespec;
  string datafilespec;
  string outputfilespec;
  string command;
  MPI_Status status;
  string msg;


  // get the rank and size 
  MPI_Comm_rank( MPI_COMM_WORLD, &rank );
  MPI_Comm_size( MPI_COMM_WORLD, &size );

  MPI_Recv( buffer, 1024, MPI_CHAR, MPI_ANY_SOURCE, MPI_ANY_TAG, MPI_COMM_WORLD, &status );
  filespec = buffer;
  iobfilespec = "/tmp/";
  iobfilespec += filespec;
  datafilespec = iobfilespec;
  outputfilespec = iobfilespec;
  iobfilespec += ".iob";
  datafilespec += ".dat";
  outputfilespec += ".out";

  //  cout << "Rank " << rank << ": status:" << p2_main() << endl;

//    outputfile.open( iobfilespec.c_str(), ios::out );

//    do
//      {
//        MPI_Recv( buffer, 1024, MPI_CHAR, MPI_ANY_SOURCE, MPI_ANY_TAG, MPI_COMM_WORLD, &status );
//        msg = buffer;
//        if( msg != "EXECUTE" )
//  	outputfile << buffer << endl;
//      } while( msg != "EXECUTE" );

//    outputfile.close();
//    command = "asp2 -e " + iobfilespec + " < " + datafilespec + " > " + outputfilespec;
//    cout << "Rank " << rank << ": status:" << system( command.c_str() ) << endl;
}















