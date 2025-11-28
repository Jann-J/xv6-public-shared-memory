#include "param.h"
#include "types.h"
#include "mmu.h"
#include "memlayout.h"
#include "spinlock.h"
#include "shm.h"
#include "stat.h"
#include "user.h"
#include "ipc.h"
void all_info() {
	struct shmid_ds s;
	printf(1, "------ Shared Memory Segments --------\n");
	printf(1, "key    shmid    perms    bytes    nattch\n");
	for(int id = 1; id <= SHM_MAX; id++){
		if(shmctl(id, IPC_STAT, &s) >= 0){
			printf(1, "%d     %d       %d       %d       %d\n",
					s.shm_perm.key,
					id,
					s.shm_perm.mode & 0777,
					s.shm_segsz,
					s.shm_nattch);
		}
	}
}

void limits() {
	struct shminfo info;
	int r = shmctl(0, IPC_INFO, (void*)&info);
	if(r < 0){
		printf(1, "limits not fetched\n");
		return;
	}
	printf(1, "------ Shared Memory Limits --------\n");
	printf(1, "Maximum segment size(kbytes) %d\n", info.shmmax);
	printf(1, "Maximum number of segments %d\n", info.shmmni);
	printf(1, "Total shared memory %d\n", info.shmseg);
}

void info_id(int id) {
	struct shmid_ds s;
	if(shmctl(id, IPC_STAT, &s) >= 0) {
		printf(1, "id %d\n", id);
		printf(1, "key %d\n", s.shm_perm.key);
		printf(1, "size %d\n", s.shm_segsz);
		printf(1, "nattch %d\n", s.shm_nattch);
		printf(1, "mode %d\n", s.shm_perm.mode);
	} else {
		printf(1, "id %d not found\n");
	}
}

int main(int argc, char *argv[]) {
	if(argc == 1) {
		all_info();
		exit();
	}

	if(argc == 2 && strcmp(argv[1], "-m") == 0){
		all_info();
		exit();
	}

	if(argc == 2 && strcmp(argv[1], "-l") == 0){
		//limits(); --> not working in ctl
		exit();
	}

	if(argc == 3 && strcmp(argv[1], "-i") == 0){
		int id = atoi(argv[2]);
		info_id(id);
		exit();
	}

	printf(1, "usage: ipcs | ipcs -m| ipcs -l| ipcs -i id\n");
	exit();
}
