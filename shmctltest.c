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

void out(char *s) {
  printf(1, "%s\n", s);
}

int
main(void)
{
  int id, id2, r;
  struct shmid_ds buf;
  struct shmid_ds tmp;
  //struct shminfo info;

  out("start shmctl tests");

  // create a segment with owner rw
  id = shmget(4000, 4096, IPC_CREAT | 0600);
  if(id < 0) { out("create failed"); exit(); }
  printf(1, "created id %d\n", id);

  char *data = shmat(id, 0, 0);
  // ipc stat with permission ok
  r = shmctl(id, IPC_STAT, &buf);
  if(r < 0) {
    out("ipc_stat failed unexpectedly");
  } else {
    printf(1, "stat ok size %d nattch %d mode %d\n", buf.shm_segsz, buf.shm_nattch, buf.shm_perm.mode);
  }
  shmdt(data);

  // ipc stat without read permission
  id2 = shmget(4001, 4096, IPC_CREAT); // mode zero
  if(id2 < 0) out("create no perm failed");
  r = shmctl(id2, IPC_STAT, &buf);
  if(r >= 0) out("ipc_stat should have failed for no read perm");

  // ipc set change mode
  memset(&tmp, 0, sizeof(tmp));
  tmp.shm_perm.mode = 0777;
  r = shmctl(id, IPC_SET, &tmp);
  if(r < 0) out("ipc_set failed");
  r = shmctl(id, IPC_STAT, &buf);
  if(r < 0) out("stat after set failed");
  else printf(1, "mode after set %x\n", buf.shm_perm.mode);

  //info check after fixing the function

  // shm_stat for same id
  r = shmctl(id, SHM_STAT, &buf);
  if(r < 0) out("shm_stat failed");
  else printf(1, "shm_stat returned id %d size %x\n", r, buf.shm_segsz);

  // invalid shmid negative
  r = shmctl(-1, IPC_STAT, &buf);
  if(r >= 0) out("invalid negative shmid should fail");

  // invalid shmid too large
  r = shmctl(SHM_MAX + 10, IPC_STAT, &buf);
  if(r >= 0) out("invalid large shmid should fail");

  // remove and check attach fails
  r = shmctl(id, IPC_RMID, 0);
  if(r < 0) out("ipc_rmid failed");
  // after rmid, attaching should fail
  char *p = shmat(id, 0, 0);
  if(p != (void*)-1) out("shmat after rmid should fail");
  else out("attach after rmid correctly failed");

  // create and remove when nattch zero immediate free
  int id3 = shmget(4002, 8192, IPC_CREAT | 0666);
  if(id3 < 0) out("create id3 fail");
  r = shmctl(id3, IPC_RMID, 0);
  if(r < 0) out("ipc_rmid id3 fail");

  // try ipc_set with bad buf pointer value to force fault
  r = shmctl(id2, IPC_SET, (struct shmid_ds*)0xdeadbeef);
  if(r >= 0) out("ipc_set with bad pointer should fail");

  out("done shmctl tests");
  exit();
}

