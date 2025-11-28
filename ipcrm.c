#include "param.h"
#include "types.h"
#include "mmu.h"
#include "memlayout.h"
#include "spinlock.h"
#include "shm.h"
#include "stat.h"
#include "user.h"
#include "ipc.h"

void rm_id(int id){
	int r = shmctl(id, IPC_RMID, 0);
	if(r < 0)
		printf(1, "ipcrm cannot remove id %d\n", id);
	else
		printf(1, "removed id %d\n", id);
}

//void rm_key(int key){
//	int id = shmget(key, 0, 0);
//	if(id < 0){
//		printf(1, "no segment with key %d\n", key);
//		return;
//	} else if (id == 0){
//		exit();
//	}
//	rm_id(id);
//}

void rm_all(){
	struct shmid_ds s;
	for(int id = 1; id <= SHM_MAX; id++){
		if(shmctl(id, IPC_STAT, &s) >= 0) {
			if(id != IPC_PRIVATE)
				rm_id(id);
		}
	}
}

int main(int argc, char *argv[]){
	if(argc < 2){
		printf(1, "usage: ipcrm -m id | -M key | -a\n");
		exit();
	}

	if(strcmp(argv[1], "-a") == 0){
		rm_all();
		exit();
	}

	if(argc < 3){
		printf(1, "usage: ipcrm -m id | -a\n");
		exit();
	}

	if(strcmp(argv[1], "-m") == 0){
		int id = atoi(argv[2]);
		rm_id(id);
		exit();
	}

	//if(strcmp(argv[1], "-M") == 0){
	//	int key = atoi(argv[2]);
	//	rm_key(key);
	//	exit();
	//}
	printf(1, "usage: ipcrm -m id | -a\n");
	exit();
}

