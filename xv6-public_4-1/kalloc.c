// Physical memory allocator, intended to allocate
// memory for user processes, kernel stacks, page table pages,
// and pipe buffers. Allocates 4096-byte pages.

#include "types.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "mmu.h"
#include "spinlock.h"
#include "proc.h"

#define SWAP_PAGES 128
static char swap_bitmap[SWAP_PAGES/8];
pte_t* walkpgdir(pde_t *pgdir, const void *va,int alloc);
extern struct page *lru_head;
extern struct page pages[];
extern struct page* select_victim_page(void);
extern void lru_remove(struct page*);
extern void swapwrite(char *pa,int blkno);
int find_free_swap_slot(void);

void freerange(void *vstart, void *vend);
extern char end[]; // first address after kernel loaded from ELF file
                   // defined by the kernel linker script in kernel.ld

struct run {
  struct run *next;
};

struct {
  struct spinlock lock;
  int use_lock;
  struct run *freelist;
} kmem;

struct page pages[PHYSTOP/PGSIZE];
struct page *page_lru_head;
int num_free_pages;
int num_lru_pages;

// Initialization happens in two phases.
// 1. main() calls kinit1() while still using entrypgdir to place just
// the pages mapped by entrypgdir on free list.
// 2. main() calls kinit2() with the rest of the physical pages
// after installing a full page table that maps them on all cores.

void init_swap_bitmap(void) {
  memset(swap_bitmap, 0, sizeof(swap_bitmap));
}

void
kinit1(void *vstart, void *vend)
{
  initlock(&kmem.lock, "kmem");
  kmem.use_lock = 0;
  freerange(vstart, vend);
  init_swap_bitmap();
}

void
kinit2(void *vstart, void *vend)
{
  freerange(vstart, vend);
  kmem.use_lock = 1;
}

void
freerange(void *vstart, void *vend)
{
  char *p;
  p = (char*)PGROUNDUP((uint)vstart);
  for(; p + PGSIZE <= (char*)vend; p += PGSIZE)
    kfree(p);
}
//PAGEBREAK: 21
// Free the page of physical memory pointed at by v,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void
kfree(char *v)
{
  struct run *r;

  if((uint)v % PGSIZE || v < end || V2P(v) >= PHYSTOP)
    panic("kfree");

  // Fill with junk to catch dangling refs.
  memset(v, 1, PGSIZE);

  if(kmem.use_lock)
    acquire(&kmem.lock);
  r = (struct run*)v;
  r->next = kmem.freelist;
  kmem.freelist = r;
  if(kmem.use_lock)
    release(&kmem.lock);
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
char*
kalloc(void)
{
  struct run *r;

  try_again:
    if(kmem.use_lock){
      acquire(&kmem.lock);
    }
    r=kmem.freelist;

    if(!r){
      if(kmem.use_lock){
        release(&kmem.lock);
        //cprintf("[KALLOC] freelist empty!\n");
      }
      struct page *victim=select_victim_page();
      if (victim) {
        pte_t *pte=walkpgdir(victim->pgdir,victim->vaddr,0);
        if (pte&&(*pte & PTE_P)) {
          int blkno=find_free_swap_slot();
          if (blkno!=-1) {
            //cprintf("[SWAP-OUT] victim @ vaddr: %p (pgdir: %p), swap blk: %d\n",victim->vaddr,victim->pgdir,blkno);
            //cprintf("before swapwrite: *pte = 0x%x\n",*pte);
            //cprintf("PTE_ADDR(*pte) = 0x%x, mapped to va = %p\n",PTE_ADDR(*pte),P2V(PTE_ADDR(*pte)));

            swapwrite(P2V(PTE_ADDR(*pte)),blkno);

            *pte=(blkno<<12)|PTE_W|PTE_U;  // PTE_P 제거
            lru_remove(victim);
          }
          else {
            cprintf("[kalloc] swap-out 실패: swap 공간 부족\n");
            return 0;
          }
        }
        else {
          cprintf("[kalloc] swap-out 실패: 유효하지 않은 PTE\n");
          return 0;
        }
    }
    else {
      cprintf("[kalloc] swap-out 실패: victim 없음 (OOM)\n");
      return 0;
    }
    goto try_again;
  }

  // freelist가 존재할 경우
  kmem.freelist=r->next;
  if(kmem.use_lock){
    release(&kmem.lock);
  }
  return (char*)r;
}

int find_free_swap_slot(void) {
  for (int i=0;i<SWAP_PAGES;i++) {
    int byte_index=i/8;
    int bit_index=i%8;
    if (!(swap_bitmap[byte_index]&(1<<bit_index))) {
      swap_bitmap[byte_index]|=(1<<bit_index);
      return i;
    }
  }
  return -1;
}

void free_swap_slot(int slot) {
  if (slot<0||slot>=SWAP_PAGES)
    return;
  int byte_index=slot/8;
  int bit_index=slot%8;
  swap_bitmap[byte_index]&=~(1<<bit_index);
}
