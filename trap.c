#include "types.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "mmu.h"
#include "proc.h"
#include "x86.h"
#include "traps.h"
#include "spinlock.h"

// Interrupt descriptor table (shared by all CPUs).
struct gatedesc idt[256];
extern uint vectors[];  // in vectors.S: array of 256 entry pointers
struct spinlock tickslock;
uint ticks;

// walkpgdir() lives in vm.c; mappages() needs it to find the
// page table entry for each address.
pte_t *walkpgdir(pde_t *pgdir, const void *va, int alloc);

// Create PTEs for virtual addresses starting at va that refer to
// physical addresses starting at pa. va and size might not
// be page-aligned.
// Moved here from vm.c so the page fault handler in trap() can
// map a newly allocated page into the process page table.
int
mappages(pde_t *pgdir, void *va, uint size, uint pa, int perm)
{
  char *a, *last;
  pte_t *pte;

  a = (char*)PGROUNDDOWN((uint)va);
  last = (char*)PGROUNDDOWN(((uint)va) + size - 1);
  for(;;){
    if((pte = walkpgdir(pgdir, a, 1)) == 0)
      return -1;
    if(*pte & PTE_P)
      panic("remap");
    *pte = pa | perm | PTE_P;
    if(a == last)
      break;
    a += PGSIZE;
    pa += PGSIZE;
  }
  return 0;
}

int
allocLazyPages(struct proc *p, uint firstPage)
{
  int pagesMapped = 0;
  int pageIndex;

  for(pageIndex = 0; pageIndex < PAGES_PER_FAULT; pageIndex++){
    uint pageAddr = firstPage + pageIndex * PGSIZE;
    if(pageAddr >= p->sz)
      break;

    pte_t *pte = walkpgdir(p->pgdir, (char*)pageAddr, 0);
    if(pte != 0 && (*pte & PTE_P)){
      if(pageIndex == 0)
        return 0;
      continue;
    }

    char *newPage = kalloc();
    if(newPage == 0)
      break;
    memset(newPage, 0, PGSIZE);
    if(mappages(p->pgdir, (char*)pageAddr, PGSIZE, V2P(newPage), PTE_W|PTE_U) != 0){
      kfree(newPage);
      break;
    }
    pagesMapped++;
  }
  return pagesMapped;
}


void
tvinit(void)
{
  int i;

  for(i = 0; i < 256; i++)
    SETGATE(idt[i], 0, SEG_KCODE<<3, vectors[i], 0);
  SETGATE(idt[T_SYSCALL], 1, SEG_KCODE<<3, vectors[T_SYSCALL], DPL_USER);

  initlock(&tickslock, "time");
}

void
idtinit(void)
{
  lidt(idt, sizeof(idt));
}

//PAGEBREAK: 41
void
trap(struct trapframe *tf)
{
  if(tf->trapno == T_SYSCALL){
    if(myproc()->killed)
      exit();
    myproc()->tf = tf;
    syscall();
    if(myproc()->killed)
      exit();
    return;
  }

  switch(tf->trapno){
  case T_IRQ0 + IRQ_TIMER:
    if(cpuid() == 0){
      acquire(&tickslock);
      ticks++;
      wakeup(&ticks);
      release(&tickslock);
    }
    if (myproc() != 0 && myproc()->state == RUNNING) {
      myproc()->ticks_running++;
      myproc()->quantumTicksUsed++;
    }
    lapiceoi();
    break;
  case T_IRQ0 + IRQ_IDE:
    ideintr();
    lapiceoi();
    break;
  case T_IRQ0 + IRQ_IDE+1:
    // Bochs generates spurious IDE1 interrupts.
    break;
  case T_IRQ0 + IRQ_KBD:
    kbdintr();
    lapiceoi();
    break;
  case T_IRQ0 + IRQ_COM1:
    uartintr();
    lapiceoi();
    break;
  case T_IRQ0 + 7:
  case T_IRQ0 + IRQ_SPURIOUS:
    cprintf("cpu%d: spurious interrupt at %x:%x\n",
            cpuid(), tf->cs, tf->eip);
    lapiceoi();
    break;

  //PAGEBREAK: 13
  default:
    if(myproc() == 0 || (tf->cs&3) == 0){
      // In kernel, it must be our mistake.
      cprintf("unexpected trap %d from cpu %d eip %x (cr2=0x%x)\n",
              tf->trapno, cpuid(), tf->eip, rcr2());
      panic("trap");
    }
    // In user space, assume process misbehaved.

    // Lazy page allocation: a page fault from user space on an address
    // below the process size means sbrk() grew the process but never
    // allocated the page. Map it now (plus the next pages under
    // ALLOCATOR=LOCALITY), then return so the process retries the
    // instruction that faulted.
    if(tf->trapno == T_PGFLT && rcr2() < myproc()->sz){
      uint faultAddr = rcr2();
      int pagesMapped = allocLazyPages(myproc(), PGROUNDDOWN(faultAddr));
      if(pagesMapped > 0){
        cprintf("[%s] pid %d %s: page fault at 0x%x, mapped %d page(s) from 0x%x\n",
                ALLOCATOR_NAME, myproc()->pid, myproc()->name,
                faultAddr, pagesMapped, PGROUNDDOWN(faultAddr));
        break;
      }
    }


    cprintf("pid %d %s: trap %d err %d on cpu %d "
            "eip 0x%x addr 0x%x--kill proc\n",
            myproc()->pid, myproc()->name, tf->trapno,
            tf->err, cpuid(), tf->eip, rcr2());
    myproc()->killed = 1;
  }

  // Force process exit if it has been killed and is in user space.
  // (If it is still executing in the kernel, let it keep running
  // until it gets to the regular system call return.)
  if(myproc() && myproc()->killed && (tf->cs&3) == DPL_USER)
    exit();

#if defined(PRIORITYRR)
  // yield only after the process has used its whole quantum
  if(myproc() && myproc()->state == RUNNING &&
     tf->trapno == T_IRQ0+IRQ_TIMER &&
     myproc()->quantumTicksUsed >= schedQuantum)
    yield();
#elif !defined(SJF)
  // Force process to give up CPU on clock tick.
  // If interrupts were on while locks held, would need to check nlock.
  if(myproc() && myproc()->state == RUNNING &&
     tf->trapno == T_IRQ0+IRQ_TIMER)
    yield();
#endif


  // Check if the process has been killed since we yielded
  if(myproc() && myproc()->killed && (tf->cs&3) == DPL_USER)
    exit();
}
