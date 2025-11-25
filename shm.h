// for this file we will need mmu.h spinlock.h and types.h above this
#define SHM_MAX		16 //change later
#define SHM_SEG_MAX	0x100000
#define SHM_PAGES_MAX	(SHM_SEG_MAX / PGSIZE)

#define IPC_STAT 0
#define IPC_SET  1
#define IPC_RMID 2
#define IPC_INFO 3

//permission flags
#define SHM_RDONLY	010000
#define SHM_KEY_INVALID	-1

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
	char		*pa[SHM_PAGES_MAX];	/* physical addresses of the segment*/
	int 		used;			/* 0 = free, 1 = used*/
	int		to_be_destroyed;	/* 1 = marked for deletion in ipctl*/
};

struct shm_table {
	struct spinlock lock;
	struct shmid_ds shm[SHM_MAX];
};


struct shminfo{
	uint shmmax;		/* max shm segment size = 1MB*/
	uint shmmin;		/* min shm segment size */				
	uint shmmni;		/* max number of shm segments system wide */
	uint shmseg;		/* max shm segments per process */
	uint shmall;		/* max total shared memory system wide */
};

extern struct shminfo shminfo;

//struct shm_info -> add later

extern struct shm_table shmtable;

//process loop - proc shm max
///shm table - shm max
