#include "types.h"
#include "defs.h"
#include "param.h"
#include "mmu.h"
#include "spinlock.h"
#include "memlayout.h"
#include "shm.h"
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
		if(!pa) {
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

/* finds contigous virtual memory space (page aligned) for size bytes*/
void
*findaddr(struct proc *p, int npages) {
	uint start, end;
	uint len = npages * PGSIZE; // length of contigous memory
	int overlap;
	start = HEAPLIMIT; // start to look up from heaplimit
	end = KERNBASE;
	if(start + len > end)
		return (void*)-1;
	for(uint va = start; va + len <= end; va += PGSIZE) {
		overlap = 0;
		for (int j = 0; j < SHM_MAX; j++) {
			if (p->shmid[j] == -1 || p->shm_va[j] == 0)
				continue;
			// check if any process overlap the length of virtual shm address space we want
			struct shmid_ds *s = &shmtable.shm[p->shmid[j]];
			int att_npages = PGROUNDUP(s->shm_segsz) / PGSIZE;
			if(att_npages == 0)
				continue;
			uint att_start = (uint)p->shm_va[j];
			uint att_end = att_start + att_npages * PGSIZE;

			if(!(va + len <= att_start || va >= att_end)) {
				overlap = 1;
				break;
			}
		}
		if(overlap != 1)
			return (void*)va;
	}
	return (void*)-1;
}

void
*shmat(int shmid, void *shmaddr, int flag)
{
	struct proc *p = myproc();
	struct shmid_ds *s;
	int perm = PTE_U | PTE_P;
	int npages;

	if(shmid < 0 || shmid >= SHM_MAX)
		return (void *)-1;

	acquire(&shmtable.lock);
	s = &shmtable.shm[shmid];
	//condition checks for shmid
	if(s->used != 1) {
		release (&shmtable.lock);
		return (void *)-1;
	}

	npages = PGROUNDUP(s->shm_segsz) / PGSIZE;
	if(npages == 0) {
		release(&shmtable.lock);
		return (void *)-1;
	}

	// finding virtual address region
	if(shmaddr != 0) {
		release(&shmtable.lock);
		cprintf("haven't handled this yet.\n");
		return (void *)-1;
	} else {
		shmaddr = findaddr(p, npages);
		if(shmaddr == (void*)-1) {
			release(&shmtable.lock);
			return (void*)-1;// ENOMEM
		}
	}

	// writable only if no readonly flag
	if(!(flag & SHM_RDONLY))
		perm |= PTE_W;

	for(int i = 0; i < npages; i++) {
		cprintf("shmat: attempting map: shmid=%d va=%p page=%d phys=0x%x perm=0x%x\n", shmid, (char*)shmaddr + i*PGSIZE, i, V2P(s->pa[i]), perm);
		int ret;
		if((ret = mappages(p->pgdir, (char *)shmaddr + i * PGSIZE, PGSIZE, V2P(s->pa[i]), perm)) < 0) {
			cprintf("%d\n", ret);
			// on failure, unmap the mapped pages
			for (int j = 0; j < i; j++)
				//uvmunmap(p->pgdir, (char*)shmaddr + j*PGSIZE, 1, 0);
			release(&shmtable.lock);
			return (void *)-1;
		}
	}

	// record va data in proc
	int pi;
	for(pi = 0; pi < PROC_SHM_MAX; pi++) {
		if(p->shmid[pi] == -1) {
			p->shmid[pi] = shmid;
			p->shm_va[pi] = shmaddr;
			break;
		}
	}

	// change struct shmid_ds[shmid] as well
	if(pi == SHM_MAX) {
		// on failure, unmap the mapped pages
		for (int j = 0; j < pi; j++)
			//uvmunmap(p->pgdir, (char*)shmaddr + j*PGSIZE, 1, 0);
		release(&shmtable.lock);
		return (void *)-1;
	}

	s->shm_nattch++;
	s->shm_lpid = p->pid;

	release(&shmtable.lock);
	return shmaddr;
}

void
*sys_shmat(void)
{
	int shmid, flag;
	char *addr; // how to get this as argptr makes valid address within proc()->sz which will be lesser than HEAPLIMIT
	if(argint(0, &shmid) < 0 || argptr(1, &addr, sizeof(addr)) < 0 || argint(2, &flag) < 0)
		return (void*)-1;

	return shmat(shmid, addr, flag);
}

int shmdt(void *addr){
	
	struct proc *p = myproc();
	struct shmid_ds *s;
	
	if(addr == 0){
		return -1;
	}

	acquire(&shmtable.lock);

	for(int i = 0; i < SHM_MAX; i++){
		if(p->shm_va[i] == addr && p->shmid[i] != -1){
			// detach this shared memory
			int shmid = p->shmid[i];
			if(shmid < 0 || shmid >= SHM_MAX){
				release(&shmtable.lock);
				return -1;
			}
		
			s = &shmtable.shm[shmid];

			if(s->used != 1){
				release(&shmtable.lock);
				return -1;
			}	

			s->shm_lpid = p->pid;
	        // s.shm_dtime = currtime
			s->shm_nattch--;

			if(s->shm_nattch == 0){
				//delete the segment and kfree pages

				s->used = 0; // used = 0 = free
				s->shm_perm.key = 0;
				s->shm_perm.mode = 0;
				s->shm_perm.seq++;
				s->shm_segsz = 0;
				s->shm_cpid = -1;
				s->shm_lpid = -1;
			}
			
			
			//acquire(&ptable->lock);            
    		//rmv page table mappings from process pgdir
			p->shm_va[i] = 0;
			p->shmid[i] = -1;
		    //release(&ptable->lock);
			
		}
	}
    release(&shmtable.lock);
	return 0; 
}

void 
*sys_shmdt(void)
{
	char *addr;
	if(argptr(0, &addr, sizeof(addr)) < 0)
		return (void*)-1;

	return (void*)shmdt(addr);
}

int
shmctl(int shmid, int cmd, struct shmid_ds *buf)
{
	struct shmid_ds *s;

	if(shmid >= SHM_MAX)
		return -1;

	acquire(&shmtable.lock);
	s = &shmtable.shm[shmid];

	switch(cmd){
		case IPC_RMID:
			if(s->shm_nattch == 0){
				//delete the segment and kfree pages

				s->used = 0; // used = 0 = free
				s->shm_perm.key = 0;
				s->shm_perm.mode = 0;
				s->shm_perm.seq++;
				s->shm_segsz = 0;
				s->shm_cpid = -1;
				s->shm_lpid = -1;
			}	
			else{
				s->to_be_destroyed = 1; // mark for deletion
			}
			
			break;

		case IPC_STAT:
			// copy data to buf
			if(copyout(myproc()->pgdir, (uint)buf, (char*)s, sizeof(struct shmid_ds)) < 0){
				release(&shmtable.lock);
				return -1;
			}
			break;

		case IPC_SET:
			struct shmid_ds tmp;
        	// copy user data into temp kernel struct cpoyin
        	memmove(&tmp, buf, sizeof(struct shmid_ds));
        	// update only allowed fields
        	s->shm_perm.mode = tmp.shm_perm.mode;
        	break;
		
			default:
        		release(&shmtable.lock);
        		return -1;
	}

	release(&shmtable.lock);
    return 0;
}

void
*sys_shmctl(void){
	int shmid, cmd;
	struct shmid_ds *buf;
	if(argint(0, &shmid) < 0 || argint(1, &cmd) < 0 || argptr(2, (void*)&buf, sizeof(*buf)) < 0)
		return (void*)-1;

	return (void*)shmctl(shmid, cmd, buf);
}


