#include "types.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "mmu.h"
#include "proc.h"
#include "x86.h"
#include "traps.h"
#include "spinlock.h"

extern void free_swap_slot(int slot);

// Interrupt descriptor table (shared by all CPUs).
struct gatedesc idt[256];
extern uint vectors[];  // in vectors.S: array of 256 entry pointers
struct spinlock tickslock;
uint ticks;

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
  // swap in 구현
  if (tf->trapno==T_PGFLT) {
    uint addr=rcr2();
    struct proc *p=myproc();
    if (addr>=KERNBASE|| addr==0xffffffff) {
    //cprintf("[SWAP-IN] Invalid addr: 0x%x, killing proc\n",addr);
    p->killed=1;
    return;
    }
  //cprintf("[SWAP-IN] page fault @ addr: 0x%x (eip: 0x%x, err: %d)\n",addr,tf->eip,tf->err);
  pte_t *pte=walkpgdir(p->pgdir,(void*)addr,0);
  //if (!pte) {
    //cprintf("[SWAP-IN] walkpgdir returned NULL\n");
    //}
  //else if (*pte&PTE_P) {
      //cprintf("[SWAP-IN] Page already present in memory\n");
  //}
  if (pte&&!(*pte&PTE_P)) {  // PTE_P 없으면 스왑 아웃 상태일 가능성
    int blkno=(*pte)>>12;
    //cprintf("[SWAP-IN] Block number from PTE: %d\n", blkno);
    char *mem=kalloc();
    if (mem==0) {
      //cprintf("[SWAP-IN] kalloc 실패 (메모리 부족)\n");
      p->killed=1;
      return;
    }

    swapread(mem,blkno);
    *pte =V2P(mem)|PTE_P|PTE_W|PTE_U;   // 다시 PTE 설정
    free_swap_slot(blkno);
    //int found = 0;
    // page 구조체 갱신
    for (int i=0;i<MAX_PSYC_PAGES;i++) {
      if (PGROUNDDOWN((uint)p->pages[i].vaddr)==PGROUNDDOWN(addr)) {
        p->pages[i].pgdir=p->pgdir;
        p->pages[i].vaddr=(char*)addr;
        lru_add(&p->pages[i]);  // LRU에 다시 등록
        //cprintf("[SWAP-IN] Page 구조체 갱신 & LRU 등록 완료\n");
        //found=1;
        break;
      }
    }
    //if(!found)
      //cprintf("[SWAP-IN] WARNING: page 구조체 못 찾음\n");
      lcr3(V2P(p->pgdir));  // TLB flush
      //cprintf("[SWAP-IN] 복구 완료: addr=0x%x, blkno=%d\n",addr,blkno);
      return;
    }
  }

  switch(tf->trapno){
  case T_IRQ0 + IRQ_TIMER:
    if(cpuid() == 0){
      acquire(&tickslock);
      ticks++;
      wakeup(&ticks);
      release(&tickslock);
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

  // Force process to give up CPU on clock tick.
  // If interrupts were on while locks held, would need to check nlock.
  if(myproc() && myproc()->state == RUNNING &&
     tf->trapno == T_IRQ0+IRQ_TIMER)
    yield();

  // Check if the process has been killed since we yielded
  if(myproc() && myproc()->killed && (tf->cs&3) == DPL_USER)
    exit();
}
