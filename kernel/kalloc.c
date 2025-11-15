// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

void freerange(void *pa_start, void *pa_end);

extern char end[]; // first address after kernel.
                   // defined by kernel.ld.

struct run {
  struct run *next;
};

struct {
  struct spinlock lock;
  struct run *freelist;
} kmem[NCPU];

void
kinit()
{
  char namebuf[16];
  for (int i = 0; i < NCPU; i++) {
    snprintf(namebuf, sizeof(namebuf), "kmem%d", i);
    initlock(&kmem[i].lock, namebuf);
    kmem[i].freelist = 0;
  }
  freerange(end, (void*)PHYSTOP);
}

void
freerange(void *pa_start, void *pa_end)
{
  char *p;
  p = (char*)PGROUNDUP((uint64)pa_start);
  for(; p + PGSIZE <= (char*)pa_end; p += PGSIZE)
    kfree(p);
}

// Free the page of physical memory pointed at by pa,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void
kfree(void *pa)
{
  struct run *r;

  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

  // Fill with junk to catch dangling refs.
  memset(pa, 1, PGSIZE);

  r = (struct run*)pa;

  push_off();
  int id = cpuid();
  pop_off();

  acquire(&kmem[id].lock);
  r->next = kmem[id].freelist;
  kmem[id].freelist = r;
  release(&kmem[id].lock);
}

static int
steal_from_victim(int dest_id, int victim_id) {
  if (dest_id == victim_id) return 0;

  acquire(&kmem[victim_id].lock);
  struct run *vlist = kmem[victim_id].freelist;
  if (vlist == 0) {
    release(&kmem[victim_id].lock);
    return 0;
  }

  int n = 0;
  for(struct run *p = vlist; p; p = p->next) {
    n++;
  }

  if (n == 1) {
    kmem[victim_id].freelist = 0;
    struct run *taken = vlist;
    release(&kmem[victim_id].lock);

    // put the taken node into dest's freelist
    acquire(&kmem[dest_id].lock);
    taken->next = kmem[dest_id].freelist;
    kmem[dest_id].freelist = taken;
    release(&kmem[dest_id].lock);
    return 1;
  }

  int take = n / 2;
  struct run *taken_head = vlist;
  struct run *cur = vlist;
  struct run *prev = 0;
  for (int i = 0; i < take; i++) {
    prev = cur;
    cur = cur->next;
  }
  prev->next = 0;
  kmem[victim_id].freelist = cur;
  release(&kmem[victim_id].lock);

  acquire(&kmem[dest_id].lock);
  prev->next = kmem[dest_id].freelist;
  kmem[dest_id].freelist = taken_head;
  release(&kmem[dest_id].lock);

  return 1;
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void *
kalloc(void)
{
  struct run *r;

  push_off();
  int id = cpuid();
  pop_off();

  acquire(&kmem[id].lock);
  r = kmem[id].freelist;
  if(r) {
    kmem[id].freelist = r->next;
    release(&kmem[id].lock);
    memset((char*)r, 5, PGSIZE); // fill with junk
    return (void*)r;
  }
  release(&kmem[id].lock);
  for (int i = 0; i < NCPU; i++) {
    if (i == id) continue;
    if (steal_from_victim(id, i)) {
      acquire(&kmem[id].lock);
      r = kmem[id].freelist;
      if (r) {
        kmem[id].freelist = r->next;
        release(&kmem[id].lock);
        memset((char*)r, 5, PGSIZE);
        return (void*)r;
      }
      release(&kmem[id].lock);
    }
  }
  return (void*)r;
}
