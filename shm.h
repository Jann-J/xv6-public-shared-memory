// for this file we will need mmu.h spinlock.h and types.h above this
#define SHM_MAX		16 //change later
#define SHM_SEG_MAX	0x100000
#define SHM_PAGES_MAX	(SHM_SEG_MAX / PGSIZE)

#define IPC_STAT 0
#define IPC_SET  1
#define IPC_RMID 2

//permission flags
#define SHM_RDONLY	010000
#define SHM_KEY_INVALID	-1

// shm errors
#define EPERM            1      /* Operation not permitted */ .
#define ENOENT           2      /* No such file or directory */.
#define EAGAIN          11      /* Try again */.
#define ENOMEM          12      /* Out of memory */
#define EACCES          13      /* Permission denied */.
#define EFAULT          14      /* Bad address */.
#define EEXIST          17      /* File exists */.
#define EINVAL          22      /* Invalid argument */.
#define ENFILE          23      /* File table overflow */.
#define ENOSPC          28      /* No space left on device */.

struct ipc_perm {
	int		key;		/* Key supplied to shmget() */
	unsigned short	mode;		/* Permissions + SHM_DEST and
                                           SHM_LOCKED flags */
	unsigned short	seq;		/* Sequence number */
};

struct shmid_ds {
	struct ipc_perm shm_perm;		/* Ownership and permissions */
	uint		shm_segsz;		/* Size of segment (bytes) */
	int		shm_cpid;		/* PID of creator */
	int		shm_lpid;		/* PID of last shmat(2)/shmdt(2) */
	uint		shm_nattch;		/* No. of current attaches */
	//time_t dtime; time dettached
	char		*pa[SHM_PAGES_MAX];	/* physical addresses of the segment*/
	int 		used;			/* 0 = free, 1 = used*/
	int to_be_destroyed;		/* 1 = marked for deletion in ipctl*/
};

struct shm_table {
	struct spinlock lock;
	struct shmid_ds shm[SHM_MAX];
};

extern struct shm_table shmtable;
