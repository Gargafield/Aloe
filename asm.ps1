
nasm.exe -f win64 test_asm.asm -o test_asm.obj
cl.exe /c test_c.c
link.exe /out:test.exe test_asm.obj test_c.obj
./test.exe
