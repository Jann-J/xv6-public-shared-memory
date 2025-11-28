#include "param.h"
#include "types.h"
#include "mmu.h"
#include "memlayout.h"
#include "spinlock.h"
#include "shm.h"
#include "stat.h"
#include "user.h"
#include "fs.h"
#include "fcntl.h"
#include "syscall.h"
#include "traps.h"
#include "ipc.h"

void show(int id) {
  struct shmid_ds s;
  int r = shmctl(id, IPC_STAT, &s);
  if(r < 0) {
    printf(1, "stat %d failed\n", id);
    return;
  }
  printf(1, "id %d size %d nattch %d mode %o\n",
        id, s.shm_segsz, s.shm_nattch, s.shm_perm.mode);
}

void
shmtest(void)
{
    int shmid;
    char *a;

    printf(1, "\nSHM TEST START\n");

    // 1. Create SHM
    shmid = shmget(1234, 1035, IPC_CREAT | 0666);
    if (shmid < 0) {
        printf(1, "shmget failed\n");
        exit();
    }
    printf(1, "created shm id: %d\n", shmid);

    // 2. Attach
    a = shmat(shmid, 0, 0);
    if (a == (void*)-1) {
        printf(1, "shmat failed\n");
        exit();
    }
    printf(1, "shmat successful\n");

    // 3. Write & read in parent
    strcpy(a, "hello parent");
    printf(1, "parent reads: %s\n", a);

    // 4. Fork test
    int pid = fork();
    if (pid < 0) {
        printf(1, "fork failed\n");
        exit();
    }
    else if (pid == 0) {
        show(shmid);
	    char *args[] = { "ls", 0 };
	    exec("ls", args);
	    printf(1, "child exec failed\n");
	    exit();
	    // Child
        // char *b = shmat(shmid, 0, 0);
        // if (b == (void*)-1) {
        //     printf(1, "child shmat failed\n");
        //     exit();
    	//     }
        // printf(1, "child shmat successful\n");

        // printf(1, "child reads: %s\n", b);

        // strcpy(b, "hello child");
        // printf(1, "child wrote: %s\n", b);

        // exit();
    }
    show(shmid);
    show(shmid);
    // Parent waits for child
    wait();
    // exec test
	show(shmid);
    // 5. Parent detaches
    if (shmdt(a) < 0)
        printf(1, "shmdt failed\n");
    else
        printf(1, "shmdt successful\n");

    // 6. Fill segments until SHM_MAX
    printf(1, "filling shm segments...\n");

    int ids[SHM_MAX+1];
    for (int i = 0; i < SHM_MAX; i++) {
        ids[i] = shmget(2000 + i, 4096, IPC_CREAT | 0666);
        if (ids[i] < 0) {
            printf(1, "Reached limit at %d segments\n", i);
            break;
        }
    }

    // 7. IPC_STAT test
    struct shmid_ds ds;
    if (shmctl(shmid, IPC_STAT, &ds) < 0)
        printf(1, "IPC_STAT failed\n");
    else
        printf(1, "IPC_STAT success, size=%d, nattch=%d\n",
               ds.shm_segsz, ds.shm_nattch);

    // 8. IPC_SET — change mode only
    struct shmid_ds ds2;
    memset(&ds2, 0, sizeof(ds2));
    ds2.shm_perm.mode = 0777;

    if (shmctl(shmid, IPC_SET, &ds2) < 0)
        printf(1, "IPC_SET failed\n");
    else
        printf(1, "IPC_SET success: new mode=0777\n");

    // 9. IPC_RMID
    if (shmctl(shmid, IPC_RMID, 0) < 0)
        printf(1, "IPC_RMID failed\n");
    else
        printf(1, "IPC_RMID success\n");

    // 10. IPC_INFO
    struct shminfo info;
    if (shmctl(0, IPC_INFO, (void*)&info) < 0)
        printf(1, "IPC_INFO failed\n");
    else {
        printf(1, "IPC_INFO success:\n");
        printf(1, "  shmmax = %d\n", info.shmmax);
        printf(1, "  shmmin = %d\n", info.shmmin);
        printf(1, "  shmmni = %d\n", info.shmmni);
        printf(1, "  shmseg = %d\n", info.shmseg);
        printf(1, "  shmall = %d\n", info.shmall);
    }

    printf(1, "==== SHM TEST FINISHED ====\n");
}

int
main(int argc, char *argv[])
{
    shmtest();
    exit();
}
