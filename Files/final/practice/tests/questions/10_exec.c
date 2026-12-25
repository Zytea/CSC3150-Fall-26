/*
 * Question 10: exec builds the first stack       (Homework 3)
 *
 * Map only the top page of the stack. Then, from STACK_TOP down, push
 *   1) every argument string
 *   2) the array of their addresses, ending with 0
 * sp is always a multiple of 16 and never below STACK_LIMIT.
 *
 * Example, argv = {"echo", "hi", 0}:
 *
 *   STACK_TOP ->  +-----------+
 *                 | "echo"    |  <- ustack[0]
 *                 | "hi"      |  <- ustack[1]
 *                 | ustack[]  |  <- the final sp
 *                 +-----------+
 *
 * Given:
 *   uint64 uvmalloc(pagetable_t pagetable, uint64 from, uint64 to, int perm);
 *                        map new pages [from, to), readable. 0 on failure
 *   int copyout(pagetable_t pagetable, uint64 sz, uint64 va,
 *               char *src, uint64 len);
 *                        copy to the new stack. -1 on failure.
 *                        It maps missing stack pages by itself
 *   uint64 strlen(char *s);            length without the ending 0
 */
#include "xv6.h"

// part of kexec(): return the final sp, or 0 on failure
uint64 build_stack(pagetable_t pagetable, uint64 sz, char **argv)
{
    uint64 sp, argc;
    uint64 ustack[MAXARG];

//{
    // 1. map only the top page, writable
    if (uvmalloc(pagetable, «STACK_TOP - PGSIZE», «STACK_TOP», PTE_W) == 0)
        goto bad;

    // 2. sp starts at the top
    sp = «STACK_TOP»;
//}

    for (argc = 0; argv[argc] != 0; argc++) {
//{
        // 3. make room for the string and its ending 0
        sp -= «strlen(argv[argc]) + 1»;

        // 4. go down to a multiple of 16
        sp -= «sp % 16»;

        // 5. below the limit: fail
        if («sp < STACK_LIMIT»)
            goto bad;

        // 6. copy the string to sp, remember its address
        if (copyout(pagetable, sz, «sp», argv[argc], strlen(argv[argc]) + 1) < 0)
            goto bad;
        ustack[argc] = «sp»;
//}
    }

//{
    // 7. the array ends with 0
    ustack[argc] = «0»;

    // 8. room for argc + 1 addresses, a multiple of 16, not below the limit
    sp -= «(argc + 1) * sizeof(uint64)»;
    sp -= sp % 16;
    if (sp < STACK_LIMIT)
        goto bad;

    // 9. copy the array
    if (copyout(pagetable, sz, sp, (char *)ustack, «(argc + 1) * sizeof(uint64)») < 0)
        goto bad;
    return sp;
//}

bad:
    return 0;
}
