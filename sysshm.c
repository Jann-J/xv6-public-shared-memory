//
// system calls related to shared memory
// calls into shmc.c
//

#include "types.h"
#include "defs.h"
#include "param.h"
#include "mmu.h"
#include "proc.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "shm.h"
#include "erno.h"

int
sys_shmget(void)
{
        int key, size, flag;
        if(argint(0, &key) < 0 || argint(1, &size) < 0 || argint(2, &flag) < 0)
                return -1;

        if(size <= 0 || size > SHM_SEG_MAX)
                return -EINVAL;

        return shmget(key, size, flag);
}

void
*sys_shmat(void)
{
        int shmid, flag;
        char *addr;
        if(argint(0, &shmid) < 0 || argptr(1, &addr, sizeof(addr)) < 0 || argint(2, &flag) < 0)
                return (void*)-1;

        return shmat(shmid, addr, flag);
}

int
sys_shmdt(void) {
	return 0;
}

int
sys_shmctl(void) {
	return 0;
}
