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

int
main()
{
    int id, id2;
    char *a, *b;

    run("start crash test");
	fork();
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

