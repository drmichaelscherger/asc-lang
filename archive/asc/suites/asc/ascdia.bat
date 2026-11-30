@ECHO OFF
..\..\asc1\asc1 -e %1.asc    >%1.dia
..\..\asc2\asc2 -e %1.iob  <%1.dat  >>%1.dia
erase %1.iob
erase %1.lst

