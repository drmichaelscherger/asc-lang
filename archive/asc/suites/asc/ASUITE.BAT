@echo on
erase asuite.tst
call asc12 suite1
call asc12 suite2
call asc12 suite3
call asc12 suite4
call asc12 suite5
call asc12 suite6
call asc12 suite7
call asc12 suite8
call asc12 suite9
call asc12 suite10
call asc12 suite11
call asc12 suite12
call asc12 suite13
call asc12 suite14
call asc12 suiten
call asc12 suiteio
call asc12 suite40
call asc12 suite52
call asc12 suite55
call asc12 suite56
call asc12 suite57
call asc12 suite58
call asc12 suite59
call asc12 suite61
..\..\asc1\Debug\asc1 -e suite62a.asc >>asuite.tst
..\..\asc1\Debug\asc1 -e suite62b.asc >>asuite.tst
call asc12 suite62
erase suite62a.iob
erase suite62a.lst
erase suite62b.iob
erase suite62b.lst
call asc12 suite63
call asc12 suite64
call asc12 suite65
call asc12 suite66
call asc12 suite67
call asc12 suite68
call asc12 suite70
call asc12 suite71
call asc12 suite72
call asc12 suite73
call asc12 suite74
call asc12 suiteioa
call asc12 load
call asc12 suite99
comp asuite.tst asuite.std  /l /n=5000
