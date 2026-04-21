#include "types.h"
#include "x86.h"
#include "defs.h"
#include "date.h"
#include "param.h"
#include "memlayout.h"
#include "mmu.h"
#include "proc.h"
#include "spinlock.h"
#include "fs.h"
#include "sleeplock.h"
#include "file.h"

int
sys_fork(void)
{
  return fork();
}

int
sys_exit(void)
{
  exit();
  return 0;  // not reached
}

int
sys_wait(void)
{
  return wait();
}

int
sys_kill(void)
{
  int pid;

  if(argint(0, &pid) < 0)
    return -1;
  return kill(pid);
}

int
sys_getpid(void)
{
  return myproc()->pid;
}

int
sys_sbrk(void)
{
  int addr;
  int n;

  if(argint(0, &n) < 0)
    return -1;
  addr = myproc()->sz;
  if(growproc(n) < 0)
    return -1;
  return addr;
}

int
sys_sleep(void)
{
  int n;
  uint ticks0;

  if(argint(0, &n) < 0)
    return -1;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(myproc()->killed){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

// return how many clock tick interrupts have occurred
// since start.
int
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

// System call 함수 구현(getnice)
int sys_getnice(void){
	int pid;
	if (argint(0,&pid)<0){
		return -1;
	}
	return getnice(pid);
}

// System call 함수 구현 (setnice)
int sys_setnice(void){
	int pid, num;
	if (argint(0,&pid)<0||argint(1,&num)<0){
		return -1;
	}
	return setnice(pid,num);
}

// System call 함수 구현 (ps)
void sys_ps(void){
	int pid;
	if (argint(0,&pid)<0){
		return;
	}
	ps(pid);
}

// System call 함수 구현 (mmap)
extern struct mmap_area mmap_areas[MAX_MMAP];
int sys_mmap(void)
{
  int addr,length,prot,flags,fd,offset;
  struct file *f=0;

  if(argint(0,&addr)<0||argint(1,&length)<0||
     argint(2,&prot)<0||argint(3,&flags)<0||
     argint(4,&fd)<0||argint(5,&offset)<0)
    return 0;

  if(length%PGSIZE!=0||addr%PGSIZE!=0)
    return 0;

  struct proc *curproc=myproc();

  if(!(flags&MAP_ANONYMOUS)){
    if(fd<0||fd>=NOFILE||curproc->ofile[fd]==0)
      return 0;
    f=curproc->ofile[fd];
  }

  for(int i=0;i<MAX_MMAP;i++){
    if(mmap_areas[i].p==0){
      mmap_areas[i].f=f;
      mmap_areas[i].addr=addr;
      mmap_areas[i].length=length;
      mmap_areas[i].offset=offset;
      mmap_areas[i].prot=prot;
      mmap_areas[i].flags=flags;
      mmap_areas[i].p=curproc;

      if(flags&MAP_POPULATE){
        for(int j=0;j<length;j+=PGSIZE){
          char *mem=kalloc();
          if(mem==0)
            return 0;

          memset(mem,0,PGSIZE);

          uint va=MMAPBASE+addr+j;

          if(mappages(curproc->pgdir,(char*)va,PGSIZE,V2P(mem),
              (prot&PROT_WRITE?PTE_W:0)|PTE_U)<0)
            return 0;

          if(f){
            f->off=offset+j;
            fileread(f,mem,PGSIZE);
          }
        }
      }

      return MMAPBASE+addr;
    }
  }

  return 0;
}

// System call 함수 구현 (munmap)
int sys_munmap(void)
{
  int addr;
  if (argint(0, &addr)<0)
    return -1;

  struct proc *p=myproc();
  struct mmap_area *ma=0;

  for (int i=0; i<MAX_MMAP; i++) {
    if (mmap_areas[i].p==p) {
      uint start=MMAPBASE+mmap_areas[i].addr;
      uint end=start+mmap_areas[i].length;

      if (addr>=start&&addr<end) {
        ma=&mmap_areas[i];
        break;
      }
    }
  }

  if (!ma)
    return -1;

  uint start=MMAPBASE+ma->addr;
  uint end=start+ma->length;
  int length= end-addr;  // 해제할 길이 = (끝 - 요청 주소)

  for (int off=0; off<length; off+=PGSIZE) {
    uint va =addr+off;
    pte_t *pte=walkpgdir(p->pgdir, (void *)va, 0);
    if (pte&&(*pte&PTE_P)) {
      char *pa=(char *) P2V(PTE_ADDR(*pte));
      kfree(pa);
      *pte=0;
    }
  }

  // Case 1: 앞부분 해제
  if (addr==start&&length<ma->length) {
    ma->addr+=length;
    ma->length-=length;
  }
  // Case 2: 뒷부분 해제
  else if (addr>start&&addr+length==end) {
    ma->length=addr-start;
  }
  // Case 3: 중간 해제
  else if (addr>start&&addr+length<end) {
    int old_end_offset=ma->addr+ma->length;
    int cut_offset=addr-start;
    ma->length=cut_offset;
    for (int i=0; i<MAX_MMAP; i++) {
      if (mmap_areas[i].p==0) {
        mmap_areas[i]= *ma;
        mmap_areas[i].addr=(addr+length)-MMAPBASE;
        mmap_areas[i].length=old_end_offset-(addr+length);
        break;
      }
    }
  }
  // Case 4: 전체 해제
  else if (addr==start && length==ma->length) {
    memset(ma, 0, sizeof(struct mmap_area));
  }

  lcr3(V2P(p->pgdir));  // TLB flush
  return 1;
}


int sys_freemem(void)
{
  return countfreepages();
}
