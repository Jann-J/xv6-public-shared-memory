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

void run(char *s) {
  printf(1, "%s\n", s);
}

int
main()
{
  int id;
  char *a, *b;

  run("start shmdt tests");

  id = shmget(2000, 4096, IPC_CREAT | 0666);
  if(id < 0) {
    run("create fail");
    exit();
  }

  a = shmat(id, 0, 0);
  if(a == (void*)-1) {
    run("attach fail");
    exit();
  }

  strcpy(a, "hello");

  run("test double detach");
  if(shmdt(a) < 0)
    run("first detach ok");
  if(shmdt(a) >= 0)
    run("double detach should fail");

  run("test detach wrong address");
  if(shmdt(a + 128) >= 0)
    run("wrong addr should fail");

  run("test detach null");
  if(shmdt(0) >= 0)
    run("null should fail");

  run("attach again");
  b = shmat(id, 0, 0);
  if(b == (void*)-1) {
    run("reattach fail");
    exit();
  }

  strcpy(b, "world");

  run("destroy segment");
  if(shmctl(id, IPC_RMID, 0) < 0)
    run("rmid fail");

  run("detach after rmid");
  if(shmdt(b) < 0)
    run("detach after rmid fail");

  run("detach same addr again");
  if(shmdt(b) >= 0)
    run("double detach after rmid should fail");

  run("attach after rmid should fail");
  if(shmat(id, 0, 0) != (void*)-1)
    run("attach after rmid should not work");

  run("fork detach test");
  int pid = fork();
  if(pid == 0) {
    char *c = shmat(id, 0, 0);
    if(c != (void*)-1) {
      run("child attach after rmid should fail");
    }
    exit();
  }
  wait();

  run("shmdt tests end");
  exit();
}

