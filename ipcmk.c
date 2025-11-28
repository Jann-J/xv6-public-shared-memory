#include "param.h"
#include "types.h"
#include "mmu.h"
#include "memlayout.h"
#include "spinlock.h"
#include "shm.h"
#include "stat.h"
#include "user.h"
#include "ipc.h"

int parse_mode(char *sm){
	int m = 0;
	for(int i = 0; sm[i]; i++)
		m = m * 8 + (sm[i] - '0');
	return m;
}

int parse_size(char *ss){
	int n = 0;
	for(int i = 0; ss[i]; i++){
		if(ss[i] < '0' || ss[i] > '9')
			return -1;
		n = n * 10 + (ss[i] - '0');
	}
	return n;
}

int main(int argc, char *argv[]){
	int size = 0;
	int mode = 0644;

	if(argc < 3){
		printf(1, "usage: ipcmk -M size [-p mode]\n");
		exit();
	}

	for(int i = 1; i < argc; i++){
		if(strcmp(argv[i], "-M") == 0){
			if(i + 1 >= argc){
				printf(1, "no size\n");
				exit();
			}
			size = parse_size(argv[i + 1]);
			i++;
			continue;
		}
		if(strcmp(argv[i], "-p") == 0){
			if(i + 1 >= argc){
				printf(1, "no mode with -p\n");
				exit();
			}
			mode = parse_mode(argv[i + 1]);
			i++;
			continue;
		}
	}

	if(size == 0){
		printf(1, "usage: ipcmk -M size [-p mode]\n");
		exit();
	}

	int id = shmget(2147483647, size, IPC_CREAT | mode); //INT_MAX
	if(id < 0){
		printf(1, "shmget: access denied\n");
		exit();
	}

	printf(1, "shmid %d\n", id);
	exit();
}

