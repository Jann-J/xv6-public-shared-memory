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

    printf(1, "\nstarting shmat tests...\n");

    // Test 1: Basic segment creation
    id = shmget(1111, 4096, IPC_CREAT | 0666);
    if(id < 0) { 
        printf(1, "error: shmget failed\n");
        exit();
    }
    printf(1, "created segment id %d\n", id);

    // Test 2: First attach with NULL address (auto-allocation)
    b = shmat(id, 0, 0);
    if(b == (void*)-1){
        printf(1, "error: first shmat failed\n");
        exit();
    }
    printf(1, "first shmat successful at %p\n", b);

    // Test 3: Write and read from segment
    strcpy(b, "hello world");
    printf(1, "written and read: '%s'\n", b);

    // Test 4: Second attach with aligned address and SHM_RND
    uint aligned = HEAPLIMIT + 0x10000;  // Use aligned address
    a = shmat(id, (void*)aligned, SHM_RND);
    if(a == (void*)-1){
        printf(1, "error: second shmat failed\n");
        exit();
    }
    printf(1, "second shmat successful at %p\n", a);

    // Test 5: Verify data is shared
    printf(1, "read from second attach: '%s'\n", a);
    strcpy(a, "modified");
    printf(1, "after modification: '%s'\n", b);

    // Test 6: Verify different VA for double attach
    if(a != b) {
        printf(1, "different addresses for double attach: a=%p, b=%p\n", a, b);
    }

    // Test 7: Detach both
    if(shmdt(a) < 0) {
        printf(1, "error: shmdt(a) failed\n");
    } else {
        printf(1, "detached first attachment\n");
    }
    
    if(shmdt(b) < 0) {
        printf(1, "error: shmdt(b) failed\n");
    } else {
        printf(1, "detached second attachment\n");
    }

    // Test 8: Create multiple small segments
    printf(1, "creating multiple segments...\n");
    int ids[10];
    void *addrs[10];
    int count = 0;
    for(int i = 0; i < 10; i++){
        ids[i] = shmget(5000 + i, 4096, IPC_CREAT | 0777);
        if(ids[i] < 0) break;
        addrs[i] = shmat(ids[i], 0, 0);
        if(addrs[i] == (void*)-1) {
            break;
        }
        count++;
    }
    printf(1, "created and attached %d segments\n", count);

    // Test 9: Cleanup multiple segments
    for(int i = 0; i < count; i++){
        shmdt(addrs[i]);
        shmctl(ids[i], IPC_RMID, 0);
    }
    printf(1, "cleaned up multiple segments\n");

    // Test 10: Large segment
    printf(1, "testing large segment...\n");
    id2 = shmget(9999, 10 * 4096, IPC_CREAT | 0666);
    if(id2 > 0) {
        void *m = shmat(id2, 0, 0);
        if(m != (void*)-1) {
            printf(1, "large segment attached at %p\n", m);
            strcpy((char*)m, "large segment test");
            printf(1, "large segment data: '%s'\n", (char*)m);
            shmdt(m);
        }
        shmctl(id2, IPC_RMID, 0);
    }

    // Test 11: Final cleanup
    shmctl(id, IPC_RMID, 0);
    printf(1, "shmat tests complete\n\n");
}

void shmctl_test(){
    int id, id2, r;
    struct shmid_ds buf;

    printf(1, "\nstarting shmctl tests...\n");

    // Test 1: Create segment
    id = shmget(4000, 4096, IPC_CREAT | 0600);
    if(id < 0) {
        printf(1, "error: shmget failed\n");
        exit();
    }
    printf(1, "created segment id %d\n", id);

    // Test 2: IPC_STAT on valid segment
    r = shmctl(id, IPC_STAT, &buf);
    if(r < 0) {
        printf(1, "error: ipc_stat failed\n");
        exit();
    }
    printf(1, "ipc_stat ok - size=%d nattch=%d mode=0%o\n", 
           buf.shm_segsz, buf.shm_nattch, buf.shm_perm.mode);

    // Test 3: Attach and verify nattch increases
    char *data = shmat(id, 0, 0);
    if(data == (void*)-1) {
        printf(1, "error: shmat failed\n");
        exit();
    }
    r = shmctl(id, IPC_STAT, &buf);
    printf(1, "after attach, nattch=%d\n", buf.shm_nattch);

    // Test 4: Write and read data
    strcpy(data, "test data");
    printf(1, "data in segment: '%s'\n", data);

    // Test 5: IPC_SET - change mode
    int new_mode = 0777;
    r = shmctl(id, IPC_SET, (struct shmid_ds*)new_mode);
    if(r < 0) {
        printf(1, "error: ipc_set failed\n");
    } else {
        r = shmctl(id, IPC_STAT, &buf);
        printf(1, "ipc_set ok - new mode=0%o\n", buf.shm_perm.mode);
    }

    // Test 6: SHM_STAT
    r = shmctl(id, SHM_STAT, &buf);
    if(r < 0) {
        printf(1, "error: shm_stat failed\n");
    } else {
        printf(1, "shm_stat ok - returned index=%d size=%d\n", r, buf.shm_segsz);
    }

    // Test 7: Detach
    shmdt(data);
    r = shmctl(id, IPC_STAT, &buf);
    printf(1, "after detach, nattch=%d\n", buf.shm_nattch);

    // Test 8: IPC_RMID (immediate removal since nattch=0)
    r = shmctl(id, IPC_RMID, 0);
    if(r < 0) {
        printf(1, "error: ipc_rmid failed\n");
    } else {
        printf(1, "ipc_rmid ok (immediate removal)\n");
    }

    // Test 9: Deferred deletion test
    id2 = shmget(4001, 8192, IPC_CREAT | 0666);
    char *data2 = shmat(id2, 0, 0);
    if(data2 != (void*)-1) {
        strcpy(data2, "deferred test");
        
        // Mark for removal while attached
        r = shmctl(id2, IPC_RMID, 0);
        printf(1, "ipc_rmid with nattch>0 - marked for deferred deletion\n");
        
        // Verify still accessible
        r = shmctl(id2, IPC_STAT, &buf);
        if(r >= 0) {
            printf(1, "segment still accessible: nattch=%d mode=0%o\n", 
                   buf.shm_nattch, buf.shm_perm.mode);
        }
        
        // Data should still be accessible
        printf(1, "data still accessible: '%s'\n", data2);
        
        // Detach - should trigger actual deletion
        shmdt(data2);
        printf(1, "detached - segment now freed\n");
    }

    // Test 10: IPC_INFO
    struct shminfo info;
    r = shmctl(0, IPC_INFO, (struct shmid_ds*)&info);
    if(r < 0) {
        printf(1, "error: ipc_info failed\n");
    } else {
        printf(1, "ipc_info ok:\n");
        printf(1, "  shmmax=%d shmmin=%d shmmni=%d shmseg=%d shmall=%d\n",
               info.shmmax, info.shmmin, info.shmmni, info.shmseg, info.shmall);
    }

    // Test 11: Multiple segments operations
    printf(1, "testing multiple segment lifecycle...\n");
    int test_ids[5];
    for(int i = 0; i < 5; i++) {
        test_ids[i] = shmget(5000 + i, 4096, IPC_CREAT | 0666);
        if(test_ids[i] > 0) {
            char *p = shmat(test_ids[i], 0, 0);
            if(p != (void*)-1) {
                strcpy(p, "segment data");
                shmdt(p);
            }
            shmctl(test_ids[i], IPC_RMID, 0);
        }
    }
    printf(1, "multiple segment test complete\n");

    printf(1, "shmctl tests complete\n\n");
}

void shmdt_test(){
    int id;
    char *a, *b;
    
    printf(1, "\nstarting shmdt tests...\n");
    
    // Create segment
    id = shmget(2000, 4096, IPC_CREAT | 0666);
    if(id < 0) {
        printf(1, "error: create failed\n");
        exit();
    }
    printf(1, "created segment id %d\n", id);
    
    // Attach
    a = shmat(id, 0, 0);
    if(a == (void*)-1) {
        printf(1, "error: attach failed\n");
        exit();
    }
    strcpy(a, "hello");
    printf(1, "attached and wrote data\n");
    
    // First detach - should succeed
    if(shmdt(a) < 0) {
        printf(1, "error: first detach failed\n");
    } else {
        printf(1, "first detach ok\n");
    }
    
    // Reattach
    b = shmat(id, 0, 0);
    if(b == (void*)-1) {
        printf(1, "error: reattach failed\n");
        exit();
    }
    strcpy(b, "world");
    printf(1, "reattached ok, data='%s'\n", b);
    
    // Mark for destruction while attached
    if(shmctl(id, IPC_RMID, 0) < 0) {
        printf(1, "error: rmid failed\n");
    } else {
        printf(1, "segment marked for destruction\n");
    }
    
    // Detach after RMID - should succeed and free segment
    if(shmdt(b) < 0) {
        printf(1, "error: detach after rmid failed\n");
    } else {
        printf(1, "detached after rmid - segment freed\n");
    }
    
    printf(1, "shmdt tests complete\n\n");
}

void shmget_test(){
    int id, id2, i;
    int key;
    int ids[32];
    struct shmid_ds d;
    
    printf(1, "\nstarting shmget tests...\n");
    
    // Test 1: Create with normal key
    printf(1, "test: create with normal key\n");
    id = shmget(1234, 4096, IPC_CREAT | 0666);
    if(id < 0) {
        printf(1, "error: failed\n");
        exit();
    }
    printf(1, "created segment with key 1234, id=%d\n", id);
    
    // Test 2: Get existing without IPC_CREAT
    printf(1, "test: get existing without ipc_creat\n");
    id2 = shmget(1234, 4096, 0);
    if(id2 < 0) {
        printf(1, "error: failed\n");
    } else {
        printf(1, "got existing segment, id=%d\n", id2);
    }
    
    // Test 3: Get existing with IPC_CREAT only
    printf(1, "test: get existing with ipc_creat\n");
    id2 = shmget(1234, 4096, IPC_CREAT);
    if(id2 < 0) {
        printf(1, "error: failed\n");
    } else {
        printf(1, "got existing segment with ipc_creat, id=%d\n", id2);
    }
    
    // Test 4: Private keys give new IDs
    printf(1, "test: ipc_private gives unique ids\n");
    int p1 = shmget(IPC_PRIVATE, 1000, 0600);
    int p2 = shmget(IPC_PRIVATE, 1000, 0600);
    if(p1 < 0 || p2 < 0) {
        printf(1, "error: private creation failed\n");
    } else if(p1 == p2) {
        printf(1, "error: private ids must be different\n");
    } else {
        printf(1, "ipc_private created unique segments: %d, %d\n", p1, p2);
    }
    
    int p3 = shmget(IPC_PRIVATE, 1000, 0600);
    if(p3 == p1 || p3 == p2) {
        printf(1, "error: reused private id\n");
    } else {
        printf(1, "third ipc_private unique: %d\n", p3);
    }
    
    // Test 5: Size zero
    printf(1, "test: size zero\n");
    id2 = shmget(6000, 0, IPC_CREAT);
    if(id2 < 0) {
        printf(1, "error: size zero failed\n");
    } else {
        printf(1, "size zero segment created, id=%d\n", id2);
    }
    
    // Test 6: Smaller size request on existing
    printf(1, "test: smaller size request on existing\n");
    shmget(3333, 2048, IPC_CREAT);
    id2 = shmget(3333, 512, IPC_CREAT);
    if(id2 < 0) {
        printf(1, "error: smaller request failed\n");
    } else {
        printf(1, "smaller size request ok, id=%d\n", id2);
    }
    
    // Test 7: Permission mask
    printf(1, "test: permission mask\n");
    id = shmget(4444, 4096, IPC_CREAT | 0400);
    if(shmctl(id, IPC_STAT, &d) < 0) {
        printf(1, "error: stat failed\n");
    } else {
        printf(1, "permission mask set correctly: mode=0%o\n", d.shm_perm.mode);
    }
    
    // Test 8: Fill table to find limit
    printf(1, "test: fill segment table\n");
    int created = 0;
    for(i = 0; i < 32; i++) {
        key = 9000 + i;
        ids[i] = shmget(key, 4096, IPC_CREAT);
        if(ids[i] < 0) {
            break;
        }
        created++;
    }
    printf(1, "created %d segments before limit\n", created);
    
    // Cleanup filled segments
    for(i = 0; i < created; i++) {
        shmctl(ids[i], IPC_RMID, 0);
    }
    
    // Cleanup other test segments
    shmctl(shmget(1234, 0, 0), IPC_RMID, 0);
    shmctl(p1, IPC_RMID, 0);
    shmctl(p2, IPC_RMID, 0);
    shmctl(p3, IPC_RMID, 0);
    shmctl(shmget(6000, 0, 0), IPC_RMID, 0);
    shmctl(shmget(3333, 0, 0), IPC_RMID, 0);
    shmctl(shmget(4444, 0, 0), IPC_RMID, 0);
    
    printf(1, "shmget tests complete\n\n");
}
int
main(int argc, char *argv[])
{   

    test_parent_write_child_read();
    test_two_children_write_parent_read();
    shmat_test();
    shmctl_test();  
    shmdt_test();
    shmget_test();
    shmtest();
    exit();
}
