#!/bin/bash
printf "compiling...\n"
gcc -o simpleFilesys.o simpleFilesys.c

printf "################################################"
printf "\nlist files in directory\n"
./simpleFilesys.o l

printf "################################################"
printf "\nprint Invalid file type: cal is type: x\n"
./simpleFilesys.o p cal

printf "################################################"
printf "\nprint missing file: File not found\n"
./simpleFilesys.o p moo

printf "################################################"
printf "\nprint partial filename: File not found\n"
./simpleFilesys.o P m

printf "################################################"
printf "\nprint text file: msg.txt\n"
./simpleFilesys.o p msg

printf "################################################"
printf "\ncreate new file: File name already exists\n"
./simpleFilesys.o m msg

printf "################################################"
printf "\ncreate new file 'moo'\n"
./simpleFilesys.o m moo < ./testText.txt
hexdump -C floppya.img > hexdump.txt

printf "################################################"
printf "\nlist files in directory including new moo.txt\n"
./simpleFilesys.o l

printf "################################################"
printf "\nprint text file: moo.txt\n"
./simpleFilesys.o p moo

printf "################################################"
printf "\nprint file that partial exists moobile: File not found\n"
./simpleFilesys.o p moobile

printf "################################################"
printf "\ndelete non-existing file 'moobile'\n"
./simpleFilesys.o d moobile

printf "################################################"
printf "\ndelete file 'moo'\n"
./simpleFilesys.o d moo
hexdump -C floppya.img > hexdumpDel.txt

printf "################################################"
printf "\nlist files in directory including new moo.txt\n"
./simpleFilesys.o l

printf "################################################"
printf "\nno arguments given\n"
./simpleFilesys.o

printf "################################################"
printf "\ninvalid argument given\n"
./simpleFilesys.o huh

printf "################################################"
printf "\nRestoring floppya.img to original data"
cp "./floppya_Original.img" ./floppya.img
printf "\nRestore complete\n"
