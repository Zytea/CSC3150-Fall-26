# Lec 2: Four Fundamental OS Concepts

## Exam Facts

- **4 concepts**:
  1. **Thread** = execution context: 1) PC, 2) GPRs, 3) execution flags, 4) stack, 5) memory state
  2. **Address space** = accessible addresses + their state
  3. **Process** = address space + $\ge 1$ threads + resources
  4. **Dual mode**: mode bit: **kernel = 0**, **user = 1**
- thread = **concurrency**, address space = **protection**
- **One core, many processes**:
  - **multiprogramming**: several processes in memory at once
  - **multitasking**: multiprogramming + switches on the timer
  - a switch saves the **CPU registers**, 1)–3)
- **Prohibited in user mode**:
  1. changing the page table pointer (`satp`)
  2. disabling interrupts (`sstatus.SIE`)
  3. direct HW access
  4. writing kernel memory

| Transfer | Event | From | Resumes at |
|---|---|---|---|
| **Syscall** | internal, synchronous | process, **requested** | after the `ecall`, result in `a0` |
| **Interrupt** | external, asynchronous | device | the next instruction |
| **Trap/exception** | internal, synchronous | process, **not requested** | the failed instruction if fixed<br>else the process is killed |

- **Does it enter the kernel?**
  - a library call: only through a syscall (`open` always; `fread`, `malloc` sometimes)
  - an instruction: only when it fails (NULL dereference ✅, `add` overflow ❌)
  - a device: by an interrupt (timer, network packet)
- **Kernel entry**, the same HW step for all 3:
  1. save the uPC and the mode
  2. set kernel mode
  3. jump to the handler from the interrupt vector
- **RISC-V**: uPC → `sepc`, event number → `scause`, jump to `stvec`
- **Privileged return** (`sret`), the only way back: user mode, `PC = uPC`

| State | Saved by | Where |
|---|---|---|
| uPC, mode, event number | HW | special registers |
| GPRs, execution flags | handler | kernel stack |
| stack, memory state | no one | stay in memory |

- **B&B**, one pair per process:

  $$
  \begin{aligned}
  \text{translated at load:}\quad & \text{Base} \le \text{address} < \text{Bound}\\
  \text{translated on the fly:}\quad & \text{virtual} < \text{Bound}\\
  & \text{physical} = \text{Base} + \text{virtual}
  \end{aligned}
  $$

| I/O read | Who copies | Interrupts |
|---|---|---|
| Polling | CPU | none: the CPU busy-waits |
| Interrupt-driven | CPU | one per buffer-full |
| DMA | device controller | one per block |

## 1. Virtualization

- ==**Virtualization**==: the illusion that each process uses its own machine.
  - with infinite memory and processors
  - the cost: a hit in performance
- The OS virtualizes HW to processes.
  - it provides high-level abstractions: process, thread, socket
- The OS's 3 roles:
  1. **referee**: manages resource sharing, protection, isolation
  2. **illusionist**: hides HW complexity, provides clean abstractions
  3. **glue**: provides higher-level services (file systems, networking, windows)

### 1.1 Virtual Machines

- ==**Hypervisor**==: creates virtual machines.
- ==**Virtual machine**==: virtualizes HW to an OS, providing the same HW abstraction.
  - each OS has the illusion of using the same physical machine
  - **fault isolation**: an OS crash doesn't affect other OSes
- The hypervisor runs on the HW (==**type 1**==) or on a host OS, OS 0 (==**type 2**==).

## 2. Running a Program

- The OS's bottom line: **run programs**:
  1. write them and compile them
  2. load the executable's code and static data into memory
  3. create the stack and heap
  4. transfer control to the program
  5. provide services, protect the OS and the program

> [!NOTE]
>
> **Q. How could a system be designed to allow a choice of operating system from which to boot?** *(past final)*
>
> Each OS sits in its own disk region. The system boots first into a ==**boot manager**== (GRUB).
>
> **What would the bootstrap program need to do?**
>
> 1. at power-on the CPU starts at a fixed address in **ROM**, where the bootstrap program (firmware) sits: RAM is volatile, empty at power-on, while ROM keeps its contents
> 2. the **bootstrap program** initializes CPU registers, device controllers, memory
> 3. it loads the boot manager from a known disk location, transfers control to it
> 4. the **boot manager** shows a menu of the OSes, takes the default if no choice
> 5. it loads the chosen OS's kernel, transfers control to it
> 6. the **kernel** fills the interrupt vector, starts `init` in user mode

### 2.1 Fetch, Decode, Execute

<img src="assets/lec02-instruction-fetch-decode-execute.png" alt="Processor fetching the instruction at the PC from memory, decoding it, executing it with registers and the ALU, next to the Von Neumann architecture of CPU, memory, input and output" style="zoom:33%;" />

Left: the processor running instructions from memory. Right: the Von Neumann architecture.

- ==**Von Neumann architecture**==: one memory for both instructions and data.
- Execution sequence:
  1. fetch the instruction at the PC
  2. decode it
  3. execute it, possibly using GPRs
  4. write results to GPRs or memory
  5. `PC = Next Instruction(PC)`
  6. repeat

## 3. Thread

- ==**Thread**== = execution context:
  1. **PC**: points at the next instruction in memory
  2. **GPRs**: intermediate values, actual values or pointers to values in memory
     - the ==**SP**== is a GPR: it holds the address of the top of the stack
  3. **execution flags**: status bits (`sstatus`, `fcsr`)
  4. **stack**
  5. **memory state**: code, static data, heap, shared with the process's other threads
- It fully describes the program's state.
- ==**CPU registers**==: 1)–3).
- ==**Executing**==: the thread's CPU registers are ==**resident**== in the processor.
  - they hold the root state of the thread
  - the rest is in memory
- ==**Suspended**==: not resident.
  - processor state points at some other thread
  - a copy of its CPU registers sits in memory
  - its 4) stack and 5) memory state stay in memory

## 4. Address Space

- ==**Address space**==: the set of accessible addresses + state associated with them.
  - 32-bit processor: $2^{32} \approx 4$ billion ($10^9$) addresses
  - 64-bit processor: $2^{64} \approx 18$ quintillion ($10^{18}$) addresses
- Without translation its addresses are physical. With translation they are virtual.
- A read or write to an address may:
  1. act like regular memory
  2. ignore writes
  3. cause an I/O operation (==**memory-mapped I/O**==)
  4. cause an exception (fault)
  5. communicate with another program
- A process's 4 ==**segments**==: code, static data, heap, stack.
  - they fill only parts of its address space

```text
       ┌──────────────┐ 0xFFF…
       │ kernel space │ fault in user mode
SP ──► │ stack ↓      │
       │ unmapped     │ fault
       │ libraries    │ shared with other programs
       │ unmapped     │ fault
       │ heap ↑       │
       │ static data  │
PC ──► │ code         │ read-only
       │ unmapped     │ fault, catches NULL pointers
       └──────────────┘ 0x000…
```

On Linux, the heap and the stack grow into the unmapped gaps.

> [!NOTE]
>
> **Q. What's in the code segment? Static data segment?**
>
> **What's in the stack segment? How is it allocated? How big is it?**
>
> **What's in the heap segment? How is it allocated? How big is it?** *(slide question)*
>
> | Segment | Holds | Allocated | Size |
> |---|---|---|---|
> | **code** | instructions | from the executable | fixed |
> | **static data** | global and static variables | from the executable | fixed at compile time |
> | **stack** | one frame per active call:<br>parameters, local variables, return address | automatically:<br>push on call, pop on return | grows down, to a fixed maximum<br>(8 MB by default on Linux)<br>one stack per thread |
> | **heap** | dynamically allocated objects | explicitly:<br>`malloc`, `free` | grows up as needed |

The slide's example (`simple.c`):

```c
#include <stdlib.h>

int global_var = 10;                            // static data

void stack_function() {
    int stack_var_in_func = 30;                 // stack
}

int main() {
    int stack_var = 20;                         // stack
    int *heap_var = (int*)malloc(sizeof(int));  // heap_var: stack, *heap_var: heap
    *heap_var = 40;                             // store a value in the heap memory
    free(heap_var);                             // the programmer frees heap memory
    return 0;
}
```

## 5. Process

- ==**Process**== = **address space + $\ge 1$ threads + resources** (open files)
  - resources: file descriptors, file system context
  - each thread has its own 1) PC, 2) GPRs, 3) execution flags, 4) stack
  - all threads share 5) memory state and the open files
- **Program**: the executable, passive. **Process**: a run of it, active.
  - an app executes as a process
  - complex apps can fork/exec child processes
- What each part encapsulates:
  - thread = **concurrency**, the "active" component
  - address space = **protection**, the "passive" component
    - keeps buggy programs from crashing the system
- Why multiple threads per address space:
  1. **parallelism**: use actual HW parallelism (multicore)
  2. **concurrency**: ease of handling I/O and other simultaneous events
- Fundamental ==**tradeoff between protection and efficiency**==:
  - communication easier within a process
  - communication harder between processes

> [!NOTE]
>
> **Q. What is a process? What is a thread? Please compare them.** *(past final, review list)*
>
> - **Process** = address space + $\ge 1$ threads + resources
> - **Thread** = execution context: 1) PC, 2) GPRs, 3) execution flags, 4) stack, 5) memory state
>
> | | Process | Thread |
> |---|---|---|
> | Encapsulates | **protection** | **concurrency** |
> | Address space | own | shared with its process's other threads |
> | Communication | hard: through the OS | easy: shared variables |
> | A bug | stays in its process | can crash all its process's threads |
> | Create, switch | heavy: a new address space | light: CPU registers and a stack |

> [!NOTE]
>
> **Q. Two threads in the same process do not share:**
>
> A. Heap
>
> B. File descriptors
>
> **C. Stack pointer**
>
> D. Global variables *(CSCI3150 Sp26 midterm)*
>
> - A, B, D ❌: one per process, shared by all its threads
> - C ✅: each thread has its own GPRs, SP among them

> [!NOTE]
>
> **Q. What are the parts of the process? What are their usages?** *(review list)*
>
> | Part | Usage |
> |---|---|
> | CPU registers, per thread | the next instruction, intermediate values |
> | stack, per thread | one frame per active call |
> | code | the program's instructions |
> | static data | global and static variables |
> | heap | dynamically allocated objects |
> | resources | open files, file system context |

### 5.1 Multiprogramming

- Several processes sit in physical memory at once.
- The basic problem of concurrency:
  - HW: single CPU, single DRAM, single I/O devices
  - processes think they have exclusive access to shared resources
  - the OS has to coordinate all activity
- The basic idea: give each process a simple virtual machine, and **multiplex in time**.

```text
CPU core │ vCPU1 │ vCPU2 │ vCPU3 │ vCPU1 │ vCPU2 │ … ──► time
```

- Each ==**virtual CPU**== (vCPU) needs a ==**state block**== to hold its CPU registers.
- Switching from one vCPU to the next:
  1. **save** the CPU registers in the current state block
  2. **load** the CPU registers from the new state block
- What triggers a switch:
  1. ==**timer**==: a HW clock that interrupts after a set period
     - the OS regains the CPU even from an infinite loop
  2. voluntary yield
  3. I/O
  4. other things
- This simple multiprogramming is **unprotected**.
  - all vCPUs share memory and I/O devices
  - each thread can access the data and instructions of every other thread
  - good for sharing, bad for protection
- It is common in:
  1. embedded apps
  2. Windows 3.1, early Macintosh: switch only with yield
  3. Windows 95–ME: switch with yield and timer

> [!NOTE]
>
> **Q. What is multiprogramming and multitasking?** *(review list)*
>
> - ==**Multiprogramming**==: several processes are kept in memory at once.
> - ==**Multitasking**== (time sharing): multiprogramming + switches on the timer.
>
> **What's their difference?**
>
> | | Multiprogramming | Multitasking |
> |---|---|---|
> | Switches when | the running process waits or gives up the CPU | + its time slice ends |
> | Result | CPU utilization ↑ | response time ↓ |
>
> Every multitasking system is multiprogrammed, not the reverse.

### 5.2 Protection and Isolation

- Why processes: the OS protects them from each other, and itself from them.
  1. **fairness** (to some degree): each process is limited to its share of CPU time, memory, I/O
  2. **reliability**:
     - bugs can only overwrite memory of the process they are in
     - compromising the OS generally causes it to crash
  3. **security & privacy**:
     - a malicious or compromised process can't read or write other processes' data
     - each process is limited to the data it is permitted to access
- **Primary mechanism**: limit the translation from program address space to physical memory.
  - a process can only touch what is mapped into its address space
- Additional mechanisms:
  - privileged instructions, I/O instructions, special registers
  - syscall processing, subsystem implementation (file access rights)

<img src="assets/lec02-protection-access.png" alt="Two processes on the OS: process 2's accesses to process 1's memory, OS memory and storage are stopped and process 2 is killed" style="zoom:33%;" />

Process 2's accesses to process 1's memory, OS memory and storage fail, and it is killed.

<img src="assets/lec02-protection-boundaries.png" alt="Processes 1 to 3 and OS memory in one physical memory, separated by a protection boundary" style="zoom:55%;" />

The OS isolates processes from each other and from itself, on the same HW.

## 6. Dual-Mode Operation

- HW provides at least two modes (at least 1 mode bit):
  1. ==**kernel mode**== ("supervisor" mode), mode bit 0: full HW access
  2. ==**user mode**==, mode bit 1: limited HW access
- RISC-V: the kernel runs in S-mode, programs in U-mode.
- Certain operations are **prohibited** in user mode:
  1. changing the page table pointer
  2. disabling interrupts
  3. interacting directly with HW
  4. writing to kernel memory
- Carefully controlled transitions, each a ==**mode switch**==:
  - user → kernel: syscalls, interrupts, exceptions
  - kernel → user: a ==**privileged return**== (sets user mode, resumes the program)
- Combined with translation, dual mode isolates programs from each other and the OS from programs.

```text
user mode (limited HW access)
  syscall ↓↑ rtn    interrupt ↓↑ rfi    exception ↓    exit ↓    exec ↑
kernel mode (full HW access)
```

`rtn` and `rfi` are the slides' privileged returns, `sret` on RISC-V.

> [!NOTE]
>
> **Q. Why does an operating system have both the user mode and the kernel mode for processes?** *(past final)*
>
> A bad program must not harm the OS or the other programs.
>
> - apps run in user mode, the OS in kernel mode
> - privileged operations in user mode cause an exception
> - apps reach privileged services only through syscalls
>
> **What are the advantages and disadvantages of the design?**
>
> - ➕
>   - **protection & isolation**: a bug or attack stays inside its process → reliability, security ↑
>   - **the OS keeps control**: only kernel mode programs the timer → fairness ↑
> - ➖
>   - **overhead**: a syscall costs far more than a function call
>   - **no direct HW access** for apps, even when faster
>   - **needs HW support**: a mode bit, privilege checks

> [!NOTE]
>
> **Q. What is dual mode in an operating system? What is its purpose?** *(2026 spring midterm)*
>
> - **Dual mode**: a HW mode bit
>   - **kernel mode**: full HW access
>   - **user mode**: privileged instructions fault
> - **Purpose**: protection: a bad app can't harm the OS or other apps

> [!NOTE]
>
> **Q. (Multiple choices) Which of the following is/are always protected instructions/operations?**
>
> A. Load (read from memory)
>
> B. Store (write to memory)
>
> **C. Halt instruction**
>
> **D. Modify the CPU mode bit**
>
> E. Call instruction
>
> **F. Operations within an event handler**
>
> G. None of the above *(CSCI3150 Sp23 midterm)*
>
> - A, B, E ❌: ordinary user instructions
> - C ✅: one program could stop the whole machine
> - D ✅: a program could give itself kernel mode
> - F ✅: the OS's event handlers run in kernel mode

> [!NOTE]
>
> **Q. In IO, what is IO protection?** *(review session)*
>
> A user program must not disrupt the system through illegal I/O.
>
> 1. interacting directly with HW is **prohibited in user mode**:
>    - I/O instructions are privileged
>    - memory-mapped device registers are mapped only in kernel space
>    - RISC-V has no I/O instructions: all its device registers are memory-mapped
> 2. programs do I/O only **through syscalls**: the kernel checks each request

> [!NOTE]
>
> **Q. Kernel mode differs from User mode in what way? (choose all that apply)**
>
> **A. The CPL (current processor level) is 0 in kernel mode and 3 in user mode for Intel processors.**
>
> **B. In Kernel mode, additional instructions become available, such as those that modify page table registers and those that enable/disable interrupts.**
>
> C. Specialized instructions for security-related operations (such as for AI acceleration) are only available from Kernel mode.
>
> **D. Control of I/O devices (such as the timer, or disk controllers) are only available from kernel mode.**
>
> **E. Pages marked as Kernel-mode in the PTEs are only available in kernel mode.** *(Berkeley CS162 Sp26 MT1)*
>
> - A ✅: x86 has 4 rings, 0 the most privileged: the kernel runs in ring 0, user code in ring 3
>   - RISC-V: S-mode, U-mode
> - B ✅: changing the page table pointer (`satp`) and disabling interrupts (`sstatus.SIE`) are privileged
> - C ❌: not part of dual mode: such instructions run in user mode
> - D ✅: direct HW access is privileged: a program could stop the timer, or write any disk block
> - E ✅: a user-mode access to a kernel-only page faults → kernel memory stays protected

### 6.1 Base and Bound

- ==**Base and bound (B&B)**==: two **special registers** delimit one region of physical memory.
  - one pair per process, shared by all its threads
  - the region holds its code, static data, heap and stacks

```text
program's view        physical memory
                FFFF… ┌─────────┐
                      │ free    │
0100… ┌──────┐  1100… ├─────────┤
      │ P1   │        │ P1      │
0000… └──────┘  1000… ├─────────┤
                      │ free    │
                      ├─────────┤
                      │ OS      │
                0000… └─────────┘
```

P1 sees 0000…–0100…. It sits at 1000…–1100… in physical memory.

- The program operates in a ==**virtual address space**==, distinct from physical memory.

```text
processor ── virtual address ──► translator ── physical address ──► memory
```

- ==**Virtual address**==: the address the program uses.
- ==**Physical address**==: the address sent to memory.

| | Translated at load | Translated on the fly |
|---|---|---|
| Program issues | 1010… (loader rewrote 0010…)<br>1000… + 0010… = 1010… | 0010… (virtual, from 0) |
| Bound holds | the end address 1100… | the length 0100… |
| HW check | $\text{Base} \le \text{address} < \text{Bound}$<br>1000… $\le$ 1010… $<$ 1100… ✅ | $\text{virtual} < \text{Bound}$<br>0010… $<$ 0100… ✅ |
| Addition on the address path | ❌ | ✅: $\text{physical} = \text{Base} + \text{virtual}$<br>1000… + 0010… = 1010… |
| Relocating loader | ✅ | ❌ |

- ==**Relocating loader**==: adds the base to every address in the program as it loads it.
- ==**Hardware relocation**==: the HW translates each address on the fly.
- Both kinds:
  - still protect the OS and isolate the program
  - give a process one contiguous region
  - ➖
    - **sharing is hard**: regions don't overlap
    - ==**external fragmentation**==: regions differ in size → free memory breaks into unusable holes
- The HW runs the check and the addition on every user-mode fetch, load and store.
  - a failed check → exception → the kernel kills the process
  - in kernel mode neither applies: the OS reaches all physical memory

> [!NOTE]
>
> **Q. Can the program touch OS? Can it touch other programs?** *(slide question)*
>
> ❌, ❌.
>
> - every address is checked against Bound, then relocated by Base
> - the OS and the other programs lie outside the process's region
> - only the kernel can set Base and Bound

> [!NOTE]
>
> **Q. Which of the following statements about Base&Bound style address translation are true? (choose all that apply)**
>
> A. Base&Bound cannot protect kernel memory from being read by user programs.
>
> **B. Sharing memory between processes is difficult.**
>
> C. Context switches incur a much higher overhead compared to use of a page table.
>
> **D. Base&Bound will lead to external fragmentation.**
>
> **E. With Base&Bound, each process can have its own version of address "0".** *(Berkeley CS162 Sp24 MT1)*
>
> - A ❌: the HW checks every user-mode address against B&B → kernel memory is out of reach
> - B ✅: regions don't overlap
> - C ❌: a switch reloads Base and Bound, as cheap as reloading `satp`
> - D ✅: regions differ in size → free memory breaks into unusable holes
> - E ✅: translated on the fly, each process's virtual 0 maps to its own Base

### 6.2 Starting a Process under B&B

- ==**uPC**==: the saved user PC, where the process resumes in user mode (`sepc`).
- ==**RTU**== (Return To Usermode): the privileged return that starts a process.

Each row is the state at that step.

| Step | mode | Base (phys)<br>P1's start | Bound (phys)<br>P1's end | uPC (virt)<br>first instruction | PC | SP (virt)<br>stack top | Next |
|---|---|---|---|---|---|---|---|
| 1. The OS loads **P1** | kernel | xxxx… | xxxx… | xxxx… | in OS code | xxxx… | privileged instructions set the special registers |
| 2. **P1** is ready | kernel | 1000… | 1100… | 0000… | at RTU<br>in OS code | 00FF… | RTU: `PC = uPC` |
| 3. **P1**'s code runs | user | 1000… | 1100… | xxxx… | 0000… (virt) | 00FF… | |

- xxxx…: a value that doesn't matter at that step.
- Bound here holds P1's physical end: 1100… = Base + the length 0100….
  - HW checks $\text{physical} < \text{Bound}$, the same test

| After RTU | virtual | $+$ Base | $=$ physical | $<$ Bound |
|---|:-:|:-:|:-:|:-:|
| **PC** | 0000… | 1000… | 1000… | 1100… ✅ |
| **SP** | 00FF… | 1000… | 10FF… | 1100… ✅ |

- To switch processes, the CPU first returns to the kernel, by one of the 3 transfers.

### 6.3 User-to-Kernel Transfers

- The 3 transfers from user mode to the kernel:
  1. ==**Syscall**==: internal, synchronous event, **requested** by the process (`exit`, `read`, `fork`)
  2. ==**Interrupt**==: external, asynchronous event, from a device (timer, I/O device)
  3. ==**Trap/exception**==: internal, synchronous event, **not requested** (segfault, divide by zero)

> On RISC-V, `div` by zero gives $-1$ and `add` wraps around on overflow, with no trap.

- A syscall is like a function call, but "outside" the process.
  - the process doesn't have the address of the system function
  - it marshals the syscall ID and args in GPRs: ID in `a7`, args in `a0`–`a5`
  - it executes the syscall instruction, `ecall` (unprivileged)
- All 3 are an ==**unprogrammed control transfer**==.
  - a switch to the OS without a direct instruction from the running process
- ==**Interrupt vector**==: a table of the address and properties of each interrupt handler.
  - indexed by the interrupt number $i$
  - filled by the OS at boot, in kernel memory

```text
interrupt number i ──► interrupt vector, entry i ──► intrpHandler_i() { … }
```

- ==**Kernel entry**==: one atomic HW step that starts all 3 transfers.

> Lec 5's and Lec 7's slides call `ecall` the "special trap instruction": it is the syscall instruction.
- On RISC-V: uPC → `sepc`, event number → `scause`, S-mode, jump to the one entry in `stvec`.
- A trap/exception, in time order:
  1. an instruction fails, the **HW** detects it
  2. kernel entry: the uPC holds the failed instruction
  3. the handler saves the CPU registers, finds the cause
  4. cause fixed → privileged return → the failed instruction runs again
  5. otherwise the OS kills the process

> [!NOTE]
>
> **Q. A processor which provides "Precise Exceptions" is one in which (choose one):**
>
> A. Instructions after the one that caused the exception are allowed to progress while the exception is being handled, but they save a precise log of changes so that the operating system can merge updated instruction state with the post-exception state.
>
> B. Important exceptions are synchronous (always occurring at the same place in the instruction stream) as opposed to asynchronous. This helps during restart after the exception is handled.
>
> **C. At the time that an exception handler begins execution, there is a well-defined instruction address in the instruction stream for which all prior instructions have committed their results and no following instructions (including the excepting one) have modified processor state.**
>
> D. Allows the Operating System to disable out-of-order execution during critical sections of the user's program, thereby preventing instructions following an exception from being partially executed.
>
> E. There is never any ambiguity as to which type of exception occurred in the user's program. *(Berkeley CS162 Sp26 MT2)*
>
> C ✅: the definition: the uPC splits finished instructions from untouched ones → fix the cause, rerun the failed instruction.

> [!NOTE]
>
> **Q. What are some things that can cause a transfer from user mode to kernel mode? (choose all that apply)**
>
> **A. User code divides by zero.**
>
> **B. The user executes a system call.**
>
> **C. A packet is received from the network.**
>
> **D. The application uses `malloc()` to allocate memory from the heap.**
>
> **E. The timer goes off.** *(Berkeley CS162 Sp24 MT1)*
>
> - A ✅: a trap/exception, as the slides count it (RISC-V's `div` returns $-1$ instead)
> - B ✅: a syscall
> - C ✅: the network card's interrupt
> - D ✅: when its heap is full, `malloc` grows it with `sbrk`, a syscall
> - E ✅: the timer interrupt
>
> The same test on other operations:
>
> - `open` ✅: a syscall, on every call
> - NULL dereference ✅: page 0 is unmapped → trap
> - integer overflow ❌: `add` wraps around, no trap
> - `fread` ✅ only when its buffer is empty: then it calls `read`

> [!NOTE]
>
> **Q. (Multiple choices) When a user application executes a divide-by-zero instruction, it causes a fault and the application is subsequently terminated.**
>
> **Which of the followings are true:**
>
> A. OS is the first to detect that a divide-by-zero fault has occurred
>
> B. Right before this fault occurs, the CPU has to be in kernel mode
>
> C. The CPU directly terminates the faulting application
>
> **D. None of the above** *(CSCI3150 Sp23 midterm)*
>
> - A ❌: the HW detects it
> - B ❌: the program runs in user mode
> - C ❌: the OS kills the process

> [!NOTE]
>
> **Q. All 3 are an UNPROGRAMMED CONTROL TRANSFER. Where does it go?** *(slide question)*
>
> To a handler in the kernel, picked by the HW, never by the process.
>
> **How do we get the system target address of the "unprogrammed control transfer"?**
>
> 1. the event has a number $i$
> 2. the HW reads entry $i$ of the interrupt vector: the handler's address and properties
> 3. kernel entry: save the uPC and the mode, set kernel mode, jump to the handler

> [!NOTE]
>
> **Q. Name three ways in which the processor can transition from user mode to kernel mode.** *(Berkeley CS162 Sp26 MT1)*
>
> 1. **syscall**: requested by the process (`ecall`)
> 2. **interrupt**: from a device (timer, network packet)
> 3. **trap/exception**: an instruction fails (segfault, divide by zero)
>
> **Can the user execute arbitrary code after the transition?**
>
> ❌: kernel entry jumps to a handler the OS put in the interrupt vector, never to an address the process picks.

> [!NOTE]
>
> **Q. Does the interrupt vector means the kernel process?** *(review session)*
>
> ❌: it is a **table**, not a process.
>
> - entry $i$ holds the address and properties of handler $i$
> - it lies in kernel memory
> - the handlers are kernel code, run in kernel mode on the interrupted CPU

> [!NOTE]
>
> **Q. Where else do you see this dispatch pattern?** *(slide question)*
>
> A number indexes a table of handler addresses.
>
> - ==**system-call table**==: the syscall ID selects the kernel function
> - **`switch` statements**: compiled into jump tables
> - **event handlers**: signal handlers, GUI callbacks

> [!NOTE]
>
> **Q. The relationship of system call and interrupt, and its differences.** *(review session)*
>
> Both are unprogrammed control transfers.
>
> - same kernel entry, through the interrupt vector
> - both end with a privileged return
>
> | | Syscall | Interrupt |
> |---|---|---|
> | Event | internal, synchronous | external, asynchronous |
> | From | process, requested | device |
> | Resumes at | after the `ecall`, result in `a0` | the next instruction |
>
> **What is the difference of api and system call.**
>
> - ==**API**==: the library functions a program calls (`read()`, `printf()`), in user mode.
> - **System call**: the actual entry into the kernel, identified by its number.
> - One API call may make one syscall, several, or none (`strlen`).

> [!NOTE]
>
> **Q. Name two differences between interrupts and synchronous exceptions (such as page faults)? Provide only one sentence per difference:** *(Berkeley CS162 Sp24 MT2)*
>
> | | Interrupt | Trap/exception |
> |---|---|---|
> | Event | external, asynchronous: between any two instructions | internal, synchronous: at the same instruction on every run |
> | Can be disabled | ✅: `sstatus.SIE` | ❌ |
> | Resumes at | the next instruction | the failed instruction, if fixed |

> [!NOTE]
>
> **Q. What is a system call.** *(review list, Berkeley CS162 Sp24 MT1)*
>
> The process requests a system service it may not perform itself (`read`, `fork`, `exit`).
>
> **How does OS switch between user mode and kernel mode?**
>
> User → kernel:
>
> 1. the program calls the library function, e.g. `read()`, in user mode
> 2. the library marshals the syscall ID in `a7`, the args in `a0`–`a5`
> 3. it executes `ecall`
> 4. kernel entry (HW): uPC → `sepc`, event number → `scause`, S-mode, jump to `stvec`
>
> In the kernel:
>
> 5. the handler saves the CPU registers on the kernel stack
> 6. it indexes the system-call table with `a7`, checks the args, runs the service
> 7. it puts the result in `a0`, adds 4 to `sepc`, restores the other CPU registers
>
> Kernel → user:
>
> 8. `sret` restores the uPC from `sepc`, sets user mode
> 9. the library returns the result to the program

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp26 MT1, Sp24 MT1, Fa21 MT1, Fa20 MT1, Su20 Quiz1, Sp18 MT1, Fa17 MT2, Stanford CS111 Sp21 M1)*
>
> **The ISA could just as well split the syscall instruction in 2: one instruction sets the mode, another calls the handler at its kernel address.** ❌: a program could set kernel mode and keep running. `ecall` sets the mode and jumps to `stvec` in one HW step: no program knows a kernel address.
>
> **On a syscall, the processor looks at which syscall it is (`open`, `read`, `write`) to pick the entry of the interrupt vector.** ❌: all syscalls share one entry.
>
> **A syscall gets a pointer to a struct in user memory. The kernel checks the struct there, then copies it into kernel memory.** ❌: copy first. Another thread can change it.
>
> **With no syscalls, a program could never enter the kernel on purpose.** ❌: it can make an instruction fail.
>
> **When a process makes a syscall, the kernel must switch the active page table (`satp`) so the handler can reach kernel memory.** ❌: every page table also maps kernel space, faulting only in user mode → kernel entry alone makes it reachable.

## 7. Interrupts and I/O

> [!NOTE]
>
> **Q. What is Interrupt?** *(past final, review list, review session, Berkeley CS162 Sp24 MT1)*
>
> An external, asynchronous event: a device signals the CPU.
>
> The CPU stops the running program, runs a kernel handler.
>
> **When it happens**:
>
> - **timer**: the running process's time slice expires
> - **I/O device**: an operation completes or input arrives
>
> The same kernel entry also starts a **syscall** and a **trap/exception** (NULL dereference).
>
> **How the OS handles it**:
>
> In HW:
>
> 1. the CPU checks for interrupts after each instruction, reads the number $i$
> 2. kernel entry, with further interrupts disabled
>
> In the kernel:
>
> 3. the handler saves the CPU registers
> 4. it finds the source: **vectored** ($i$ selects the handler) or **polling** (it asks each device)
> 5. it services the device, e.g. wakes the waiting process
> 6. the OS may switch to another process
> 7. it restores that process's CPU registers, then `sret`
>
> **What are its usages?**
>
> 1. **I/O**: the CPU runs other work during the transfer
> 2. **timer**: the OS regains the CPU even from an infinite loop → preemption, fairness
>
> **What does the interrupt controller do?**
>
> ==**Interrupt controller**== (RISC-V: the PLIC): HW between the devices and the CPU.
>
> 1. lets the OS **enable or disable** each interrupt on its own
> 2. **prioritizes** the enabled ones when several are raised at once → the CPU gets one number $i$

> [!NOTE]
>
> **Q. Briefly describe how modern computer works.** *(review list, review session)*
>
> - **HW**:
>   - one or more CPUs and device controllers share one memory
>   - each CPU repeats the instruction execution cycle
>   - each device controller has a local buffer and a few registers
> - CPUs and devices execute concurrently → they **compete for memory cycles**:
>   - memory serves as many accesses at once as it has ports
>   - a memory controller makes the others wait their turn
>
> **What is an interrupt-driven I/O cycle?** A read without DMA:
>
> 1. the driver sends an I/O request to the device controller
> 2. the controller moves data from its device into its local buffer
> 3. buffer full → it raises an interrupt
> 4. the CPU checks for interrupts after each instruction → kernel entry, the handler runs
> 5. the handler copies the data from the local buffer to memory, then `sret`
> 6. the CPU resumes the interrupted task
> 7. steps 1–6 repeat until the request is done
>
> Output done and errors raise the same interrupt.

> [!NOTE]
>
> **Q. Why do we need Direct Memory Access (DMA) mechanism?** *(past final, review list)*
>
> Without it, the CPU copies every byte. That is too costly for bulk data.
>
> ==**DMA**==: the device controller copies the whole block itself, without the CPU.
>
> - ➕
>   - one interrupt when the whole block is done
>   - the CPU runs other work meanwhile
>
> **How does DMA mechanism perform data transfer among memory and I/O devices?**
>
> The textbook's 6 steps, for a disk read of $C$ bytes into the buffer at address $X$:
>
> 1. the device driver is told to transfer disk data to the buffer at $X$
> 2. the driver tells the disk controller to transfer $C$ bytes from disk to the buffer at $X$
> 3. the disk controller initiates the DMA transfer
> 4. the disk controller sends each byte to the DMA controller
> 5. the DMA controller writes the bytes to the buffer: address ↑, $C$ ↓, until $C = 0$
> 6. $C = 0$ → the DMA controller interrupts the CPU: transfer complete
>
> Most device controllers today contain their own DMA controller.

> [!NOTE]
>
> **Q. In IO, How to Discuss the principles of I/O hardware and its complexity.** *(review session)*
>
> **Principles**:
>
> | Part | What it is |
> |---|---|
> | ==**Port**== | a connection point for one device |
> | ==**Bus**== | wires + a protocol, shared by several devices |
> | ==**Device controller**== (host adapter) | runs a port, bus or device<br>status, control and data registers |
>
> - The CPU reaches a controller's registers by:
>   1. **I/O instructions** on port addresses
>   2. **memory-mapped I/O**: ordinary loads and stores to the registers' addresses
>      - ➕
>        - one address space, one instruction set
>        - the same protection as memory
>
> **controller function.**
>
> - moves data between its device and its **local buffer**
> - shows its state and takes commands through its **status, control and data registers**
> - reports completion and errors by an **interrupt**
>
> **Interrupt(polling).** Transfer methods, CPU work ↓:
>
> 1. ==**polling**==: the CPU reads the busy bit until it clears → **busy-waits**
> 2. **interrupt-driven**: the controller interrupts when ready → the CPU works meanwhile
> 3. **DMA**: a DMA controller moves the whole block → one interrupt at the end
>
> **Complexity**: a huge diversity of devices, in function and in speed.
>
> → each kind gets its own **driver**, behind one interface: `open`, `read`, `write`, `ioctl`
