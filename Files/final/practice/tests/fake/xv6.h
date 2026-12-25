// the parts of xv6 that the questions use
#ifndef FAKE_XV6_H
#define FAKE_XV6_H
#include <string.h>

typedef unsigned int uint;
typedef unsigned char uchar;
typedef unsigned long long uint64;
typedef uint64 pte_t;
typedef uint64 pde_t;
typedef uint64 *pagetable_t;

#define PGSIZE 4096
#define PGROUNDUP(a)   (((a) + PGSIZE - 1) & ~(uint64)(PGSIZE - 1))
#define PGROUNDDOWN(a) ((a) & ~(uint64)(PGSIZE - 1))

#define PTE_V (1ULL << 0)
#define PTE_R (1ULL << 1)
#define PTE_W (1ULL << 2)
#define PTE_X (1ULL << 3)
#define PTE_U (1ULL << 4)
#define PTE_A (1ULL << 6)
#define PTE_D (1ULL << 7)
#define PA2PTE(pa)     ((((uint64)(pa)) >> 12) << 10)
#define PTE2PA(pte)    (((pte) >> 10) << 12)
#define PTE_FLAGS(pte) ((pte) & 0x3FF)

#define PROT_READ  0x1
#define PROT_WRITE 0x2
#define PROT_EXEC  0x4

#define MAXVA      (1ULL << 38)
#define TRAMPOLINE (MAXVA - PGSIZE)
#define TRAPFRAME  (TRAMPOLINE - PGSIZE)
#define USYSCALL   (TRAPFRAME - PGSIZE)
#define MAX_STACK_PAGES 16
#define STACK_TOP   (USYSCALL - PGSIZE)
#define STACK_LIMIT (STACK_TOP - MAX_STACK_PAGES * PGSIZE)
#define MAXARG 32

struct proc {
    uint64 sz;
    pagetable_t pagetable;
};

struct proc *myproc(void);
void argaddr(int i, uint64 *value);
void argint(int i, int *value);
pte_t *walk(pagetable_t pagetable, uint64 va, int alloc);
int ismapped(pagetable_t pagetable, uint64 va);
void *kalloc(void);
void kfree(void *mem);
int mappages(pagetable_t pagetable, uint64 va, uint64 size, uint64 mem, int perm);
void uvmunmap(pagetable_t pagetable, uint64 va, uint64 npages, int free);
uint64 uvmalloc(pagetable_t pagetable, uint64 from, uint64 to, int perm);
int copyin(pagetable_t pagetable, uint64 sz, char *dst, uint64 va, uint64 len);
int copyout(pagetable_t pagetable, uint64 sz, uint64 va, char *src, uint64 len);
uint64 r_sp(void);
void sfence_vma(void);
#endif
