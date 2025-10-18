#include "types.h"
#include "shm.h"
#include "defs.h"
#include "param.h"
#include "stat.h"
#include "proc.h"
#include "ipc.h"

struct shm_table shmtable;

/* Initialises lock and structs for shared memory table (shmtable) */
void
shminit(void) {
	initlock(&shmtable.lock, "shmtable");
	for(int i = 0; i < SHM_MAX; i++) {
		struct shmid_ds *s = &shmtable.shm[i];
		s->used = 0;		// not used
		s->shm_perm.key = 0;	// key is not set
		s->shm_perm.mode = 0;	// not permissions
		s->shm_perm.seq = 0;
		s->shm_segsz = 0;
		s->shm_cpid = -1;	//pid of creator
		s->shm_lpid = -1;	//pid of process that mapped or unmapped it
		s->shm_nattch = 0;	// 0 attached processes
		for (int j = 0; j < SHM_PAGES_MAX; j++)
			s->pa[j] = 0;
	}
}

int find_shm_by_key(int key)
{
	for(int i = 0; i < SHM_MAX; i++) {
		if(shmtable.shm[i].used == 1 && shmtable.shm[i].shm_perm.key == key)
			return i+1;
	}
	return -1;
}

/* returns shmid if shm is created or exists else returns -1*/
int
shmget(uint key, uint size, int shmflg) {
	int found;

	acquire(&shmtable.lock);

	found = find_shm_by_key(key);

	if(found != -1) {

		// IPC_CREAT | IPC_EXCL gives error (already exists)
		if ((shmflg & IPC_CREAT) && (shmflg & IPC_EXCL)) {
			release(&shmtable.lock);
			return -1; // EEXIST
		}

		release(&shmtable.lock);
		return found;
	}

	if (!(shmflg & IPC_CREAT)) {
		// No create flag gives error (ENOENT)
		release(&shmtable.lock);
		return -1;
	}

	//can create a shm segment
	release(&shmtable.lock);
	return -1;
}

int
sys_shmget(void)
{
	int key, size, flag;
	if(argint(0, &key) < 0 || argint(0, &size) < 0 || argint(0, &flag) < 0)
		return -1;

	if(size <= 0 || size > SHM_SEG_MAX)
		return -1;

	return shmget(key, size, flag);
}

void
*sys_shmat(void)
{
	return 0;// temp
}

int
sys_shmdt(void)
{
	cprintf("sys_shmdt called\n");
	return 0; // temp
}

int
sys_shmctl(void)
{
	cprintf("sys_shmctl called\n");
	return 0; // temp
}
