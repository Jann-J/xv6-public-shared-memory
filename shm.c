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
	int found, shmi, num_pages;
	char *pa;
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
		// No create flag gives error
		release(&shmtable.lock);
		return -1; //ENOENT
	}

	//can create a shm segment
	//look for a sturcture which isnt used
	for(shmi = 0; shmi < SHM_MAX; shmi++) {
		if(shmtable.shm[shmi].used == 0) {
			break;
		}
	}

	if(shmi == SHM_MAX) {
		release(&shmtable.lock);
		//panic
		return -1;
	}

	num_pages = PGROUNDUP(size) / PGSIZE;
	if(num_pages > SHM_PAGES_MAX) {
		//panic
		release(&shmtable.lock);
		return -1;
	}

	struct shmid_ds *s = &shmtable.shm[shmi];
	// allocation of physical pages for shared memory
	for(int i = 0; i < num_pages; i++) {
		pa = kalloc();
		if(pa == 0) {
			//panic
			for(int j = 0; j < i; j++)
				kfree(s->pa[j]);
			release(&shmtable.lock);
			return -1;
		}
		memset(pa, 0, PGSIZE);
		s->pa[i] = pa;
	}

	//initialise the shm data
	s->used = 1;
	s->shm_perm.key = key;
	s->shm_perm.mode = shmflg;
	s->shm_perm.seq++;
	s->shm_segsz = size;
	s->shm_cpid = myproc()->pid;
	s->shm_lpid = -1;
	s->shm_nattch = 0;

	release(&shmtable.lock);
	return shmi;
}

int
sys_shmget(void)
{
	int key, size, flag;
	if(argint(0, &key) < 0 || argint(1, &size) < 0 || argint(2, &flag) < 0)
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
