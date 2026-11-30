@ECHO %1.asc 
@ECHO OFF 
..\..\asc1\asc1 -e %1.asc    >>asuitedell.tst
c:\asc\source\vc\asc2\asc2\debug\asc2.exe -e %1.iob <%1.dat >>asuitedell.tst
erase %1.lst

