@ECHO OFF
..\..\asc1\asc1 -e %1.asc  
c:\asc\source\vc\asc2\asc2\debug\asc2.exe -e %1.iob <%1.dat >%1.dia
erase %1.lst

