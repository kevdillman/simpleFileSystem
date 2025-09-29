//simpleFilesys.c
//Based on a program by Michael Black, 2007
//Revised 11.3.2020 O'Neil

#include <stdio.h>

// constants for this disk
static int maxDiskSize = 261632;
static int sectorSize = 512;

void loadFileDirectory(FILE*, char [], char []);
void findFile(int [], char [],const FILE* ,const char []);
void updateDirectoryEntry(const int, const int, const char, const char [], FILE*, char [], char []);
void writeStringToDisk(const char [], FILE*, int, int);
void listFiles(const char []);
void printFile(char* [], FILE*, const char []);
void printMap(const char []);
void createFile(char* [], FILE*, char [], char []);
void deleteFile(char* [], FILE*, char [], char []);

int main(int argc, char* argv[])
{
	int i, j, size, noSecs, startPos;

	//open the floppy image
	FILE* floppy;
	floppy=fopen("floppya.img","r+");
	if (floppy==0)
	{
		printf("floppya.img not found\n");
		fclose(floppy);
		return 0;
	}

	// create arrays to hold disk map and directory
	char map[512];
	char dir[512];

	//load the disk map from sector 256 and the directory from sector 257
	loadFileDirectory(floppy, map, dir);

	// argument checker
	if(argc > 1){
		// list files
		if(*argv[1] == 'l' || *argv[1] == 'L'){
			listFiles(dir);
			fclose(floppy);
			return 0;
		}
		// print contents of a file to console
		if(*argv[1] == 'p' || *argv[1] == 'P'){
			printFile(argv, floppy, dir);
			fclose(floppy);
			return 0;
		}
		// make a new file
		if(*argv[1] == 'm' || *argv[1] == 'M'){
			createFile(argv, floppy, dir, map);
			fclose(floppy);
			return 0;
		}
		// delete a file
		if(*argv[1] == 'd' || *argv[1] == 'D'){
			deleteFile(argv, floppy, dir, map);
			fclose(floppy);
			return 0;
		}
		printf("Unrecognized selection\n");
		fclose(floppy);
		return 1;
	}
	else{
		printf("No selection given\n");
		fclose(floppy);
		return 1;
	}
	printf("Unknown error occured\n");
	fclose(floppy);
	return 1;
}

// given a disk image, array to hold sector map, and array to hold file directory
// reads the sector map and file directory from the disk image into the arrays
void loadFileDirectory(FILE* disk, char map[], char directory[]){
	//load the disk map from sector 256
	int mapSector = 256;
	fseek(disk, sectorSize * mapSector,SEEK_SET);
	for(int i = 0; i < sectorSize; i++)
		map[i]=fgetc(disk);

	//load the directory from sector 257
	int directorySector = 257;
	fseek(disk, sectorSize * directorySector,SEEK_SET);
	for (int i = 0; i < sectorSize; i++)
		directory[i]=fgetc(disk);
}

// given a file name, disk image, and directory
// fills a information array with the file's type, location, and size
void findFile(int info[], char name[], const FILE* disk, const char directory[]){
	// if searching for a open directory slot just match first character
	if (name[0] == 0){
		for (int i = 0; i < 512; i += 16){
			if(directory[i] == 0){
				info[0] = i;
				info[1] = 0;
				info[2] = 0;
				return;
			}
		}
	}

	// get length of filename
	int charCount = 0;
	while(name[charCount] != '\0')
		charCount++;

	// if filename starts with a null search for a full length name of null's
	if(charCount == 0)
		charCount = 8;

	// add a space for the null terminator
	charCount += 1;

	for (int i = 0; i < 512; i += 16) {
		// compare name in file to given file name
		for (int j = 0; j < charCount - 1; j++) {
			// if first character of directory doesn't match filename go to next file
			if (directory[i+j] != name[j]){
				break;
			}
			else{
				// if reached the end of the file name, and next character in directory name is null or checked 8 characters
				if((name[j+1] == '\0') && ((directory[i+j + 1] == 0) || (j == 7))){
					// store the file type, start sector, and number of sectors
					info[0] = i;
					info[1] = directory[i+9];
					info[2] = directory[i+10];
					return;
				}
			}
		}
	}
}

// given a directory index, free sector, file size,file type, file name, disk image, and disk directory
// adds the new file to the directory
void updateDirectoryEntry(const int index, const int size, const char fileType, const char name[], FILE* disk, char directory[], char map[]){
	const int bitsPerEntry = 16;
	int sector = 0;

	// remove file from directory
	if (fileType == 'D'){
		// mark sectors as free in disk map
		sector = directory[index + 9];
		for(int i = 0; i < size; i++)
			map[sector + i] = 0;

		// change first character in file directory to 0
		directory[index] = 0;
	}

	// add file to directory
	if(fileType == 'x' || fileType == 't'){
		// find open sector in map and claim it
		while(map[sector] != 0)
			sector++;
		map[sector] = 0xff;

		// add file info to directory
		for(int i = 0; i < 8; i++){
			directory[index + i] = name[i];
		}
		directory[index + 8] = fileType;
		directory[index + 9] = sector;
		directory[index + 10] = size;
	}

	// write directory and map to disk
	int mapSector = 256;
	fseek(disk, sectorSize * mapSector, SEEK_SET);
	for (int i=0; i<512; i++)
		fputc(map[i],disk);

	int directorySector = 257;
	fseek(disk, sectorSize * directorySector, SEEK_SET);
	for (int i=0; i<512; i++)
		fputc(directory[i],disk);
}

// given a string to save, a disk image, a start sector, and a file size
// writes the contents of the string to the disk
void writeStringToDisk(const char stringToSave[], FILE* disk, int fileStartSector, int fileSectors){
	fseek(disk, sectorSize * fileStartSector, SEEK_SET);
	for (int i = 0; i < (sectorSize * fileSectors); i++)
		fputc(stringToSave[i], disk);

}

// given a char array file directory
// prints the names of files on the disk, their size, total disk space used, and space remaining
void listFiles(const char directory[]){
	int fileCount = 0;
	int fileSize = 0;
	int totalUsedSpaced = 0;
	int diskSpaceRemaining = 0;

	// print directory
	printf("Files on Disk:\n");
	printf("Name         Size\n");
	printf("-----------------\n");

    for (int i = 0; i < 512; i += 16) {
		// if no first character skip index slot
		if (directory[i]!=0){
			// record file size and total disk usage
			fileSize = 512 * directory[i + 10];
			totalUsedSpaced += fileSize;

			int fileNameSize = 0;
			// count characters in file name
			for (int j = 0; j < 8; j++) {
				if (directory[i+j] != 0)
					fileNameSize += 1;
			}
			// fill filename
			char fileName[13] = "            \0";
			for (int j = 0; j < fileNameSize; j++)
				fileName[j] = directory[i + j];
			fileName[fileNameSize] = '.';

			// fill extension
			if ((directory[i+8]=='t') || (directory[i+8]=='T')){
				fileName[fileNameSize + 1] = 	't';
				fileName[fileNameSize + 2] = 	'x';
				fileName[fileNameSize + 3] = 	't';
			}
			else{
				fileName[fileNameSize + 1] = 	'e';
				fileName[fileNameSize + 2] = 	'x';
				fileName[fileNameSize + 3] = 	'e';
			}
			printf("%s %d\n", fileName, fileSize);
			fileCount += 1;
		}
	}
	printf("-----------------\n");
	printf("Space used: %d bytes\n", totalUsedSpaced);
	printf("Space remaining: %d bytes\n", (maxDiskSize - totalUsedSpaced));
}

// given a filename, disk image, and directory
// prints the contents of the file to the console
void printFile(char* arguments[], FILE* disk, const char directory[]){

	// find the number of characters in the provided filename
	int characters = 0;
	while(arguments[2][characters] != '\0' && arguments[2][characters] != ' ' && arguments[2][characters] != '.' && characters < 12){
		characters++;
	}

	// extract the filename into a c-string
	char filename[13];
	for(int i = 0; i < characters; i++)
		filename[i] = arguments[2][i];

	// null terminate the string
	filename[characters] = '\0';

	// get the file [0]type, [1]location, and [2]size
	int fileInfo[3] = {-1, -1, -1};
	findFile(fileInfo, filename, disk, directory);

	// ensure file is found and valid
	if(fileInfo[0] == -1){
		printf("File not found\n");
		return;
	}
	if(directory[fileInfo[0] + 8] != 't'){
		printf("Invalid file type, %s is type: %c\n",filename, directory[fileInfo[0] + 8]);
		return;
	}
	int startSector = fileInfo[1];
	int numSectors = fileInfo[2];
	if((sectorSize * numSectors) > 12288){
		printf("file too large\n");
		return;
	}

	// load the found file
	char fileBuffer[12288];
	fseek(disk, sectorSize * startSector,SEEK_SET);
	for(int i = 0; i < (sectorSize * numSectors); i++)
		fileBuffer[i]=fgetc(disk);

	// print the file
	int index = 0;
	while(fileBuffer[index] != 0){
		printf("%c", fileBuffer[index]);
		index++;
	}
	// if file doesn't end with newline add one
	if(fileBuffer[index - 1] != 10 && fileBuffer[index - 1] != 13)
		printf("\n");
}

// given a disk map
// prints the contents of the disk map
void printMap(const char map[]){
	//print disk map
	printf("Disk usage map:\n");
	printf("      0 1 2 3 4 5 6 7 8 9 A B C D E F\n");
	printf("     --------------------------------\n");
	for (int i=0; i<16; i++) {
		switch(i) {
			case 15: printf("0xF_ "); break;
			case 14: printf("0xE_ "); break;
			case 13: printf("0xD_ "); break;
			case 12: printf("0xC_ "); break;
			case 11: printf("0xB_ "); break;
			case 10: printf("0xA_ "); break;
			default: printf("0x%d_ ", i); break;
		}
		for (int j=0; j<16; j++) {
			if (map[(i * 16) + j]==-1) printf(" X"); else printf(" .");
		}
		printf("\n");
	}
}

// given a filename, disk image, disk directory, and disk map
// checks there is space available, file name is not used, then records string to file
void createFile(char* arguments[], FILE* disk, char directory[], char map[]){
	char fileName[9] = {0, 0, 0, 0, 0, 0, 0, 0, '\0'};
	int fileInfo[3] = {-1, -1, -1};

	// find first open spot in directory
	findFile(fileInfo, fileName, disk, directory);
	if(fileInfo[0] == -1){
		printf("No open space in directory\n");
		return;
	}
	int openIndex = fileInfo[0]; // record the location of the found open directory index for later

	// find the number of characters in the provided filename
	int characters = 0;
	while(arguments[2][characters] != '\0' && arguments[2][characters] != ' ' && arguments[2][characters] != '.' && characters < 12){
		characters++;
	}
	// if given file name is too long truncate it
	if (characters > 8)
		characters = 8;

	// extract the filename into a c-string
	for(int i = 0; i < characters; i++)
		fileName[i] = arguments[2][i];

	// ensure no matching filename in directory
	fileInfo[0] = -1; fileInfo[1] = -1; fileInfo[2] = -1;
	findFile(fileInfo, fileName, disk, directory);
	if(fileInfo[0] != -1){
		printf("File name already exists\n");
		return;
	}

	// create array to store input string and initialize it with null values
	char stringToSave[512];
	for (int i = 0; i < 512; i++)
		stringToSave[i] = 0;
	printf("input file contents:\n");
	fgets(stringToSave, 512, stdin);

	// add the new file to the file directory, get the new file's location and store it's data there
	updateDirectoryEntry(openIndex, 1, 't', fileName, disk, directory, map);
	findFile(fileInfo, fileName, disk, directory);
	writeStringToDisk(stringToSave, disk, fileInfo[1], fileInfo[2]);
}

// given a filename, disk image, file directory, and sector map
// checks directory for filename and if found removes from directory and sector map
void deleteFile(char* arguments[], FILE* disk, char directory[], char map[]){
	char fileName[9] = {0, 0, 0, 0, 0, 0, 0, 0, '\0'};
	int fileInfo[3] = {-1, -1, -1};

	// find the number of characters in the provided filename
	int characters = 0;
	while(arguments[2][characters] != '\0' && arguments[2][characters] != ' ' && arguments[2][characters] != '.' && characters < 12){
		characters++;
	}
	// if given file name is too long truncate it
	if (characters > 8)
		characters = 8;

	// extract the filename into a c-string
	for(int i = 0; i < characters; i++)
		fileName[i] = arguments[2][i];

	// search directory for filename
	findFile(fileInfo, fileName, disk, directory);
	if(fileInfo[0] != -1){
		char deleteFirstLetter[1] = {0};
		updateDirectoryEntry(fileInfo[0], fileInfo[2], 'D', deleteFirstLetter, disk, directory, map);
	}
	else{
		printf("File not found\n");
		return;
	}
	return;
}
