#define NPROC        64  // maximum number of processes
#define KSTACKSIZE 4096  // size of per-process kernel stack
#define NCPU          8  // maximum number of CPUs
#define NOFILE       16  // open files per process
#define NFILE       100  // open files per system
#define NINODE       50  // maximum number of active i-nodes
#define NDEV         10  // maximum major device number
#define ROOTDEV       1  // device number of file system root disk
#define MAXARG       32  // max exec arguments
#define MAXOPBLOCKS  10  // max # of blocks any FS op writes
#define LOGSIZE      (MAXOPBLOCKS*3)  // max data blocks in on-disk log
#define NBUF         (MAXOPBLOCKS*3)  // size of disk block cache
#define FSSIZE       1000  // size of file system in blocks
#define MIN_JOB_LENGTH  1   // smallest predicted job length (SJF)
#define MAX_JOB_LENGTH  20  // largest predicted job length (SJF)
#define NUM_PRIORITIES 3  // number of priorities
#define HIGHEST_PRIORITY  0   // 0 is the highest priority
#define DEFAULT_PRIORITY  1   // priority given to new processes
#define DEFAULT_QUANTUM   2   // default round-robin time quantum, in ticks
#define MIN_QUANTUM       1   // smallest allowed quantum, in ticks

#define LAZY_PAGES_PER_FAULT      1
#define LOCALITY_PAGES_PER_FAULT  3
#ifdef LOCALITY
#define PAGES_PER_FAULT  LOCALITY_PAGES_PER_FAULT
#define ALLOCATOR_NAME   "LOCALITY"
#else
#define PAGES_PER_FAULT  LAZY_PAGES_PER_FAULT
#define ALLOCATOR_NAME   "LAZY"
#endif

