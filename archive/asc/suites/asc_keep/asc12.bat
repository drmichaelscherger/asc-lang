@ECHO OFF
..\..\asc1\Debug\asc1 -e %1.asc    >>asuite.tst
..\..\asc2\Debug\asc2 -e %1.iob <%1.dat >>asuite.tst
erase %1.iob
erase %1.lst

