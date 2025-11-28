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

int main() {

  int id, id2, i;
  int key;
  int ids[32];

  run("1. create normal key");
  id = shmget(1234, 4096, IPC_CREAT | 0666);
  if(id < 0)
	  run("failed");

  run("2. get existing without create");
  id2 = shmget(1234, 4096, 0);
  if(id2 < 0)
	  run("failed");

  run("3. get existing with create only");
  id2 = shmget(1234, 4096, IPC_CREAT);
  if(id2 < 0)
	  run("failed");

  run("4. create existing with create plus excl");
  id2 = shmget(1234, 4096, IPC_CREAT | IPC_EXCL);
  if(id2 >= 0)
	  run("should have failed");

  run("5. get on unknown key without create");
  id2 = shmget(5555, 4096, 0);
  if(id2 >= 0)
	  run("should have failed");

  run("6. private key gives new id each time");
  int p1 = shmget(IPC_PRIVATE, 1000, 0600);
  int p2 = shmget(IPC_PRIVATE, 1000, 0600);
  if(p1 < 0 || p2 < 0)
	  run("failure in private creation");
  if(p1 == p2)
	  run("private ids must be different");

  run("7. private never reuses same spot");
  int p3 = shmget(IPC_PRIVATE, 1000, 0600);
  if(p3 == p1 || p3 == p2)
	  run("reused private id");

  run("8. size zero");
  id2 = shmget(6000, 0, IPC_CREAT);
  if(id2 < 0)
	  run("failed size zero");

  run("9. request larger than existing");
  shmget(7777, 1024, IPC_CREAT);
  id2 = shmget(7777, 4096, IPC_CREAT);
  if(id2 >= 0)
	  run("should have failed size grow");

  run("10. oversize segment");
  id2 = shmget(8888, 999999999, IPC_CREAT);
  if(id2 >= 0)
	  run("oversize should not succeed");

  run("11. fill table");
  for(i = 0; i < 32; i++) {
    key = 9000 + i;
    ids[i] = shmget(key, 4096, IPC_CREAT);
    if(ids[i] < 0) {
      run("stopped early");
      break;
    }
  }
  if(i < 32)
	  run("table full reached");
  else
	  run("table likely too small or too large");

  run("12. duplicate key smaller size");
  shmget(3333, 2048, IPC_CREAT);
  id2 = shmget(3333, 512, IPC_CREAT);
  if(id2 < 0)
	  run("should have succeeded smaller request");

  run("13. permission mask");
  id = shmget(4444, 4096, IPC_CREAT | 0400);
  struct shmid_ds d;
  if(shmctl(id, IPC_STAT, &d) < 0)
    run("stat failed");
  else
    printf(1, "mode is %o\n", d.shm_perm.mode);

  run("14. negative key");
  id2 = shmget(-5, 4096, IPC_CREAT);
  if(id2 >= 0) run("negative key should not be used");

  run("15. key equals zero");
  id2 = shmget(0, 4096, IPC_CREAT);
  if(id2 >= 0) run("key zero accepted");

  run("16. new key without IPC_CREAT");
  id2 = shmget(1111, 512, 0);
  if(id > 0)
	  run("should have failed.");
  run("all shmget tests done");
  exit();
}

