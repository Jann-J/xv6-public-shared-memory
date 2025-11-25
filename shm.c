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
#include "erno.h"

struct shm_table shmtable;
struct shminfo shminfo;

/* Initialises lock and structs for shared memory table (shmtable) */
void
shminit(void) {
	initlock(&shmtable.lock, "shmtable");
	for(int i = 0; i < SHM_MAX; i++) {
		struct shmid_ds *s = &shmtable.shm[i];
		s->used = 0;
		s->shm_perm.key = 0;
		s->shm_perm.mode = 0;
		s->shm_perm.seq = 0;
		s->shm_segsz = 0;
		s->shm_cpid = -1;
		s->shm_lpid = -1;
		s->shm_nattch = 0;
		for (int j = 0; j < SHM_PAGES_MAX; j++)
			s->pa[j] = 0;
	}

		shminfo.shmmax = 0x100000;   // 1 MB
    	shminfo.shmmin = 1;
    	shminfo.shmmni = SHM_MAX;    // 16
    	shminfo.shmseg = PROC_SHM_MAX;  // 8
    	shminfo.shmall = SHM_MAX * SHM_PAGES_MAX;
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
// janhavi: look at EACCESS -> ipc_perm
int
shmget(uint key, uint size, int shmflg) {
	int found, shmi, num_pages;
	char *pa;
	acquire(&shmtable.lock);

	found = find_shm_by_key(key);

	if(found != -1) {
		if ((shmflg & IPC_CREAT) && (shmflg & IPC_EXCL)) {
			release(&shmtable.lock);
			return EEXIST;
		}
		if(size > shmtable.shm[found].shm_segsz) {
			release(&shmtable.lock);
			return EINVAL;
		}
		release(&shmtable.lock);
		return found;
	}

	if (!(shmflg & IPC_CREAT)) {
		release(&shmtable.lock);
		return ENOENT;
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
		return ENOSPC;
	}

	num_pages = PGROUNDUP(size) / PGSIZE;
	if(num_pages > SHM_PAGES_MAX) {
		release(&shmtable.lock);
		return ENOSPC;
	}

	struct shmid_ds *s = &shmtable.shm[shmi];

	for(int i = 0; i < num_pages; i++) {
		pa = kalloc();
		if(!pa) {
			for(int j = 0; j < i; j++)
				kfree(s->pa[j]);
			release(&shmtable.lock);
			return ENOMEM;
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

/* finds contigous virtual memory space (page aligned) for n-pages bytes*/
void
*findaddr(struct proc *p, int npages) {
	uint start, end;
	uint len = npages * PGSIZE;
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

	if(allocshmuvm(p->pgdir, shmaddr, s->pa, npages, perm) < 0) {
		release(&shmtable.lock);
		return (void*)-1;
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
		// shift this to vm.c some how
		for (int j = 0; j < pi; j++)
			//uvmunmap
		release(&shmtable.lock);
		return (void *)-1;
	}

	s->shm_nattch++;
	s->shm_lpid = p->pid;
	
	release(&shmtable.lock);
	return shmaddr;
}



int
shmdt(void *addr)
{
	struct proc *p = myproc();
	struct shmid_ds *s;
	
 	if (addr == 0) return EINVAL;

	acquire(&shmtable.lock);

	for(int i = 0; i < PROC_SHM_MAX; i++){
		if(p->shm_va[i] == addr && p->shmid[i] != -1){
			// detach this shared memory
			int shmid = p->shmid[i];
			if(shmid < 0 || shmid >= SHM_MAX){
				release(&shmtable.lock);
				return EINVAL;
			}
		
 			s = &shmtable.shm[shmid];

 			if(s->used != 1){
 				release(&shmtable.lock);
 				return EIDRM;
 			}

 			s->shm_lpid = p->pid;
			if(s->shm_nattch > 0) s->shm_nattch--;

			int npages = PGROUNDUP(s->shm_segsz) / PGSIZE;
            if(deallocshmuvm(p->pgdir, addr, npages, 0) == 0){
					cprintf("pages unmapped.\n");
			}
			else{
					release(&shmtable.lock);
					return EFAULT;
			}    

 			if(s->shm_nattch == 0 && s->to_be_destroyed == 1){
				for(int j = 0; j < npages; j++){
                    if(s->pa[j]){
                        kfree(s->pa[j]);  // pa[j] = kernel VA
                        s->pa[j] = 0;
                    }
                }
                memset(s, 0, sizeof(*s));
 				
 				s->used = 0; // used = 0 = free
 				s->shm_perm.key = 0;
 				s->shm_perm.mode = 0;
 				s->shm_perm.seq++;
 				s->shm_segsz = 0;
 				s->shm_cpid = -1;
 				s->shm_lpid = -1;
 			}			
			
			p->shm_va[i] = 0;
			p->shmid[i] = -1;

			release(&shmtable.lock);
 			return 0;
 		}
 	}
    release(&shmtable.lock);
 	return -1;
}

int
shmctl(int shmid, int cmd, struct shmid_ds *buf)
{
	struct shmid_ds *s;
	if(shmid >= SHM_MAX) return EINVAL;
	acquire(&shmtable.lock);
	s = &shmtable.shm[shmid];
	if(s->used == 0){
        release(&shmtable.lock);
        return -EIDRM;
    }
	
	switch(cmd){ 
		case IPC_RMID:
			if(s->shm_nattch == 0){
				//delete the segment and kfree pages
				int npages = PGROUNDUP(s->shm_segsz) / PGSIZE;
        
				for (int i = 0; i < npages; i++) {
					if (s->pa[i]) {
						kfree(P2V(s->pa[i]));   
						s->pa[i] = 0;
					}
				}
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
			if(copyout(myproc()->pgdir, (uint)buf, (char *)s, sizeof(struct shmid_ds)) < 0){
				release(&shmtable.lock);
				return EFAULT;		
			}
			break;
		
		case IPC_SET:
			int mode;

			if (argptr(2, (void*)&mode, sizeof(int)) < 0){
        		release(&shmtable.lock);
        			return EFAULT;
    		}

    		s->shm_perm.mode = mode;
			break; 

		case IPC_INFO:
			if(copyout(myproc()->pgdir, (uint)buf, (char*)&shminfo, sizeof(struct shminfo)) < 0) {
    			release(&shmtable.lock);
        		return EFAULT;
			}
			break;

		default: 
			release(&shmtable.lock);
			return -1;
	}
	
	release(&shmtable.lock);
    return 0; 
}
