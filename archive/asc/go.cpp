#include <iostream>
#include <fstream>
#include <OpCode.h>
#include <string>

#include <stringutil.h>

using namespace std;

int main( int argc, char *argv )
{

	ifstream infile;
	string linebuf;
	OpCode opcodes[1000];
	int ii;
	int n;

	n = 0;
	ii = 0;

	infile.open( "suite1.iob" );

	while( getline( infile, linebuf ))
	{
		linebuf = Trim( linebuf );
		if( linebuf != "" )
		{
			opcodes[n].statement = linebuf;
			opcodes[n].nmeumonic = Token( linebuf );
			opcodes[n].opcode = Token( linebuf );
			opcodes[n].arguments = Trim( linebuf );
			n++;
		}
	}

	infile.close();

	for( ii=0; ii<n; ii++ )
	{
		cout << "Statement: >" << opcodes[ii].statement << "<" << endl;
		cout << "Nmeumonic: >" << opcodes[ii].nmeumonic << "<" << endl;
		cout << "Opcode: >" << opcodes[ii].opcode << "<" << endl;
		cout << "Arguments: >" << opcodes[ii].arguments << "<" << endl;
		cout << endl;
	}
		

	infile.close();

	return( 0 );
}
