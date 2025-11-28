// for this file we will need mmu.h spinlock.h and types.h above this
#define SHM_MAX		16 //change later
#define SHM_SEG_MAX	0x100000
#define SHM_PAGES_MAX	(SHM_SEG_MAX / PGSIZE)

// permissions used for mode of segment
//#define SHM_R		0400	// read permission
//#define SHM_W		0200	// write permission
#define MODE_MASK	0777	// mask permissions
				// other than read write

#define IPC_STAT 0
#define IPC_SET  1
#define IPC_RMID 2
#define IPC_INFO 3

//permission flags to request given flag mode segment
#define SHM_RDONLY	010000
#define SHM_RND		020000

#define SHM_DEST	01000
#define SHM_STAT	13
#define SHM_INFO	14

struct ipc_perm {
	int		key;		/* Key supplied to shmget() */
	unsigned short	mode;		/* SHM_DEST to be destroyed */
	//unsigned short	seq;		/* Sequence number
};

struct shmid_ds {
	struct ipc_perm shm_perm;		/* Ownership and permissions */
	uint		shm_segsz;		/* Size of segment (bytes) */
	//int		shm_cpid;		/* PID of creator, for debugging purposes, maybe use later.
	//int		shm_lpid;		/* PID of last shmat(2)/shmdt(2), use later.
	uint		shm_nattch;		/* No. of current attaches */
	char		*pa[SHM_PAGES_MAX];	/* physical addresses of the segment*/
	int 		used;			/* 0 = free, 1 = used*/
};

struct shm_table {
	struct spinlock lock;
	struct shmid_ds shm[SHM_MAX];
};


struct shminfo{
	uint shmmax;		/* max shm segment size */
	uint shmmin;		/* min shm segment size */
	uint shmmni;		/* max number of shm segments system wide */
	uint shmseg;		/* max shm segments per process */
	uint shmall;		/* max total shared memory system wide */
};

//extern struct shminfo shminfo; -> for ctl

extern struct shm_table shmtable;
