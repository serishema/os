## Toy OS

This is a toy OS kernel that I apparently wrote in 2021. 
There is no user space or anything yet, but it appears that I intended it to be a 
microkernel. 

I have a working uefi bootloader and working interrupts and exception handlers so the code might be interesting to someone to read.

It is for x64/amd64 only.
it uses windows .exe files for the kernel, and I appear to have written
loading of PE executables from scratch myself.

I made some uncommon design choices. 

I hope to resurrect this at some point, unfortunately I cannot find any details of the design I had
in mind at the time in my notes.
For unknown reasons this was never uploaded to github and sat on my hard drive for years.

