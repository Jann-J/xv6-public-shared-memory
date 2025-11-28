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

void run(char *msg) {
    printf(1, "%s\n", msg);
}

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
    int new_mode = 0600;

    int ret = shmctl(shmid, IPC_SET, (void *) new_mode);

    if(ret < 0){
        printf(1, "IPC_SET failed (ret=%d)\n", ret);
        exit();
    }
    else
        printf(1, "IPC_SET success\n");

    // 9. IPC_RMID
    if (shmctl(shmid, IPC_RMID, 0) < 0)
        printf(1, "IPC_RMID failed\n");
    else
        printf(1, "IPC_RMID success\n");

    // 10. IPC_INFO
    struct shminfo info;
  
    if (shmctl(0, IPC_INFO, (void *)&info) < 0) {
        printf(1, "shmctl failed ");
        exit();
    }
    printf(1, "IPC_INFO success:\n");
    printf(1, "  shmmax = %d\n", info.shmmax);
    printf(1, "  shmmin = %d\n", info.shmmin);
    printf(1, "  shmmni = %d\n", info.shmmni);
    printf(1, "  shmseg = %d\n", info.shmseg);
    printf(1, "  shmall = %d\n", info.shmall);
        
    printf(1, "==== SHM TEST FINISHED ====\n");
}
void
test_parent_write_child_read(void)
{
    int shmid;
    char *addr;
    
    printf(1, "\ntest: parent  write child read\n");
    
    shmid = shmget(5000, 4096, IPC_CREAT | 0666);
    if (shmid < 0) {
        printf(1, "shmget failed\n");
        return;
    }
    
    addr = shmat(shmid, 0, 0);
    if (addr == (void*)-1) {
        printf(1, "parent shmat failed\n");
        return;
    }
    
    strcpy(addr, "hello child!");
    printf(1, "parent says: '%s'\n", addr);
    
    int pid = fork();
        if (pid == 0) {
        
        char *child_addr = shmat(shmid, 0, 0);
        if (child_addr == (void*)-1) {
            printf(1, "child shmat failed\n");
            exit();
        }
        
        printf(1, "child reads: '%s'\n", child_addr);
        
        shmdt(child_addr);
        exit();
    }

    wait();
    
    shmdt(addr);
    shmctl(shmid, IPC_RMID, 0);
    printf(1, "done: parent  write child read\n");
}

void
test_two_children_write_parent_read(void)
{
    int shmid;
    int *numbers; 
    
    printf(1, "\ntest: two children write, parent reads \n");
    
    shmid = shmget(6000, 4096, IPC_CREAT | 0666);
    if (shmid < 0) {
        printf(1, "shmget failed\n");
        return;
    }
    
    numbers = (int*)shmat(shmid, 0, 0);
    if (numbers == (void*)-1) {
        printf(1, "parent shmat failed\n");
        return;
    }
    
    numbers[0] = 0;
    numbers[1] = 0;
    
    int pid1 = fork();
    if (pid1 == 0) {
        int *addr = (int*)shmat(shmid, 0, 0);
        addr[0] = 100;  
        printf(1, "child1 pos[0]: %d\n", addr[0]);
        shmdt(addr);
        exit();
    }
    
    // Child 2
    int pid2 = fork();
    if (pid2 == 0) {
        int *addr = (int*)shmat(shmid, 0, 0);
        addr[1] = 200; 
        printf(1, "child2 pos[1]: %d\n", addr[1]);
        shmdt(addr);
        exit();
    }
    
    wait();
    wait();
    
    printf(1, "parent reads: [%d, %d]\n", numbers[0], numbers[1]);
    
    shmdt(numbers);
    shmctl(shmid, IPC_RMID, 0);
    printf(1, "done: two children write, parent reads\n");
}

void shmat_test(){
    int id, id2;
    char *a, *b;

    run("start crash test");

    id = shmget(1111, 4096, IPC_CREAT | 0666);
    if(id < 0) { 
	    run("fail ai");
	    exit();
    }

    uint unaligned = HEAPLIMIT + 8000;   //misaligned
    b = shmat(id, 0, 0);
    if(b == (void*)-1){
	    run("fail a3");
	    exit();
    }
    //print b
    printf(1, "shmat b at %p\n", b);

    a = shmat(id, (void*)unaligned, SHM_RND);
    if(a == (void*)-1){
        printf(1, "FAIL: shmat without SHM_RND succeeded at unaligned\n");
        exit();
    } else {
        printf(1, "ok: unaligned without SHM_RND failed\n");
    }

    strcpy(a, "first");
    printf(1, "read one %s\n", a);

    //test double attach same segment
    // this must give diff pointer
    if(a != b) {
        run("VA mismatch ! yay!");
        printf(1, "a %p b %p\n", a, b);
    }

    //fill VA between heap and kernel
    run("fragment region");
    for(int i = 0; i < 16; i++){
        int t = shmget(5000 + i, 4096, IPC_CREAT | 0777);
        if(t < 0) break;
        void *x = shmat(t, 0, 0);
        if(x == (void*)-1) {
            printf(1, "fail attach at i %d\n", i);
            break;
        }
    }

    // now try a large segment which needs many pages
    // this must fail cleanly if region is fragmented
    // if your findaddr is wrong, kernel will panic or corrupt
    run("large alloc");
    id2 = shmget(9999, 20 * 4096, IPC_CREAT | 0666);
    if(id2 < 0) { run("expect fail or success depending on region"); }
    else {
        void *m = shmat(id2, 0, 0);
        if(m == (void*)-1) {
            run("large attach failed");
        } else {
            run("large attach ok");
        }
    }
    // repeated shmat on same id
    // if shm_nattch logic or pa allocation is wrong, this crashes kernel
    run("repeat attach spam");
    for(int i = 0; i < 50; i++){
        void *t = shmat(id, 0, 0);
        if(t == (void*)-1) {
            printf(1, "repeat fail at %d\n", i);
            exit();
        }
    }
    // try invalid ids
    // your bounds checking must not panic
    run("invalid id spam");
    for(int i = -50; i < 200; i++){
        shmat(i, 0, 0);
        shmat(i, (void*)1234, 0);
    }

    // detach loop
    // must not underflow nattch
    // must not free pa incorrectly
    run("detach all");
    for(int i = 0; i < 256; i++){
        int t = shmget(5000 + i, 0, 0);
        if(t > 0){
            void *u = shmat(t, 0, 0);
            if(u != (void*)-1) shmdt(u);
        }
    }

    run("final");
    exit();
}

int
main(int argc, char *argv[])
{   

    test_parent_write_child_read();
    test_two_children_write_parent_read();
    shmtest();
    exit();
}
