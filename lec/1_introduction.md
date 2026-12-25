# Lec 1: Introduction to Operating Systems

## Exam Facts

- **OS**: the layer of software between apps and HW.
  - each app gets a **virtual machine**, more convenient than raw HW
  - convenient = portability, reliability, security
- **4 tasks**: process, memory, storage, I/O management
- **Why hard**: device diversity, time scales, complexity, safety-critical
- **6 criteria**: overhead, fairness, portability, reliability, security, performance

| Role | Job | How |
|---|---|---|
| **Referee** | protection, isolation, sharing | process, dual mode, scheduling, pipes/sockets |
| **Illusionist** | clean abstractions | virtualization: all alone, all powerful, all expressive |
| **Glue** | common services | FS, UI, network |

$$
\text{availability} = \frac{\text{MTTF}}{\text{MTTF} + \text{MTTR}}
$$

## 1. Why OS Design Is Hard

- Every device runs an OS.
- Every program's performance and execution behavior depend on the OS.
- Why it's hard:
  1. **huge diversity of devices**, all communicating over the Internet
     - ==**Bell's law**==: **one new device class every 10 years**
  2. **many time scales**: **8 orders of magnitude**
  3. **growing complexity**:
     - smarter HW, legacy
     - better reliability, security, performance, energy efficiency
  4. **safety-critical**: OS failures are catastrophic

The time scales:

| Operation | Time |
|---|---:|
| L1 cache reference | 0.5 ns |
| L2 cache reference | 7 ns |
| Main memory reference | 100 ns |
| Disk seek | 10,000,000 ns |
| Send packet CA → Netherlands → CA | 150,000,000 ns |

> [!NOTE]
>
> **Q. What is caching? How is it used?** *(review list)*
>
> ==**Caching**==: copy data in use from slower storage into **faster storage**, temporarily.
>
> 1. check the cache first
> 2. **hit** → use it
> 3. **miss** → copy it in, then use it
>
> The cache is smaller → **replacement policy**.
>
> Used at every level: CPU caches hold memory data, memory holds disk data.

## 2. What Is an Operating System

- **Operating**: manages multiple tasks and users.
- **System**: interconnected components with an expected behavior at their interface.
- ==**Operating system (OS)**==: the **layer of software** between (many) apps and (diverse) HW resources.

```text
 App 1 │ App 2 │ App 3
───────┴───────┴───────  ◄ abstract machine interface
   Operating system
───────────────────────  ◄ hardware abstraction layer
       Hardware
```

- The OS implements a ==**virtual machine**== for each app, more **convenient** than raw HW.
- Convenient = **portability**, **reliability**, **security**.
- A computer system has 4 components: 1) **HW**, 2) **OS**, 3) **apps**, 4) **users**.

> [!NOTE]
>
> **Q. What is an operating system? What are the four major tasks performed by an operating system? Please explain them briefly.** *(past final, review list)*
>
> OS: the layer of software between apps and HW.
>
> - the **referee** role, in the textbook's words:
>   1. a ==**resource allocator**==: decides between conflicting requests → efficient, fair use
>   2. a ==**control program**==: controls program execution → prevents errors and improper use
> - ==**Kernel**==: the one program running at all times
>   - everything else is a system program or an app
>
> It manages the HW resources in **4 tasks**:
>
> | Task | What it does |
> |---|---|
> | **Process management** | create & delete processes<br>schedule on the CPUs<br>suspend & resume<br>synchronization, communication, deadlocks |
> | **Memory management** | track who uses which memory<br>decide what moves in and out<br>allocate & free |
> | **Storage management** | FS: create & delete files and directories<br>FS: primitives to manipulate them<br>FS: map to disk, back up<br>mass storage: free space, allocation, disk scheduling |
> | **I/O management** | buffering, caching, spooling<br>device-driver interface, specific drivers |

> [!NOTE]
>
> **Q. Please list and describe three major activities of the operating system with regard to memory management, and three major activities of the operating system with regard to secondary storage management.** *(past final)*
>
> **Memory management**:
>
> 1. track who uses which memory
> 2. decide what moves in and out
> 3. allocate & free
>
> **Secondary storage management**:
>
> 1. manage free space
> 2. allocate storage
> 3. schedule the disk

## 3. Three Roles of an OS

### 3.1 Referee

- ==**Referee**==: manages **protection, isolation, sharing** of resources.
- Lets multiple (untrusted) apps run **concurrently**.

| Problem | Question | Mechanism |
|---|---|---|
| ==**Fault isolation**== | isolate programs from each other, and the OS from programs | process, dual mode |
| ==**Resource sharing**== | which task runs next? how to split physical resources? | scheduling |
| ==**Communication**== | how can programs share results? | pipes/sockets |

> [!NOTE]
>
> **Q. What does this program (`cpu.c`) do?** *(slide question)*
>
> ```c
>     #include <stdio.h>
>
>     int main(int argc, char *argv[]) {
>         char *str = argv[1];      // NULL if no argument
>         while (1) {
>             printf("%s\n", str);  // forever
>         }
>         return 0;
>     }
> ```
>
> ```bash
> $ gcc -o cpu cpu.c -Wall
> $ ./cpu A
> $ ./cpu A & ./cpu B & ./cpu C
> $ ./cpu & ./cpu B
> ```
>
> **`./cpu A`**: prints `A` forever.
>
> **`./cpu A & ./cpu B & ./cpu C`**:
>
> - modern OS: `A`, `B`, `C` in **no fixed order**
>   - several cores: they run **in parallel**
>   - one core: the OS **preempts** them (timer interrupt)
> - up to **MacOS 9x and Windows 3.1**: only `A`, forever
>   - the OS **can't force a program to give up control**
>
> **`./cpu & ./cpu B`**:
>
> - `./cpu` has no argument → `str` is `NULL` → **segmentation fault**
> - `./cpu B` keeps printing → **fault isolation**
> - `&`: don't wait → concurrent
> - `./cpu ; ./cpu B`: wait for the exit → sequential, same result

### 3.2 Illusionist

- ==**Illusionist**==: provides **clean, easy-to-use abstractions** of physical resources.
- Masks HW restrictions through **virtualization**.
- Each app gets the illusion of:
  1. ==**all alone**==: exclusive use of resources
  2. ==**all powerful**==: infinite resources
  3. ==**all expressive**==: HW capabilities that aren't physically present

> [!NOTE]
>
> **Q. What does this program (`memory.c`) do?** *(slide question)*
>
> ```c
>     #include <stdio.h>
>     #include <stdlib.h>
>     #include <unistd.h>
>
>     int main(int argc, char *argv[]) {
>         int *p = malloc(sizeof(int));
>         printf("(%d) p: %p\n", getpid(), p);       // PID, address
>         *p = 0;
>         while (1) {
>             *p = *p + 1;
>             printf("(%d) p: %d\n", getpid(), *p);  // PID, count
>         }
>         return 0;
>     }
> ```
>
> ```bash
> $ ./memory & ./memory
> (120) p: 0x200000
> (254) p: 0x200000
> (120) p: 1
> (254) p: 1
> …
> ```
>
> Each row is the state after both processes ran that statement:
>
> | Statement | 120's `*p`<br>at `0x200000` | 254's `*p`<br>at `0x200000` |
> |---|:-:|:-:|
> | `*p = 0` | 0 | 0 |
> | `*p = *p + 1` | 1 | 1 |
> | `*p = *p + 1` | 2 | 2 |
> | `*p = *p + 1` | 3 | 3 |
>
> - Prints its PID and its `int`'s address, then counts 1, 2, 3, …
> - Two copies count **independently** → each process has its **own address space** → **all alone**
> - Same `0x200000`: same **virtual** address, different memory in each
> - It repeats only with ==**ASLR**== (address space layout randomization) off

### 3.3 Glue

- ==**Glue**==: provides a set of **common, standard services** (FS, UI, network).
- Simplifies and regularizes app design:
  1. **easier sharing**: all apps assume the same basic primitives
  2. **max reuse**: no re-implementing from scratch, components evolve independently

### 3.4 Virtual Machine

Referee + illusionist + glue ⇒ **easy-to-use virtual machine**:

- **Illusionist**: infinite processors, infinite memory
- **Glue**: storage manager, network manager, GUI
- **Referee**: programs kept apart

==**ISA**== (instruction set architecture): the HW/SW boundary.

> [!NOTE]
>
> **Q. What services do operating system provide?** *(review list)*
>
> - **Glue**: UI, program execution, I/O operations, file-system manipulation
> - **Referee**: communication, error detection, resource allocation, accounting, protection & security

## 4. Evaluation Criteria

- The abstraction must be **efficient** and **equitable**:
  - ==**Overhead**==: added resource cost of implementing an abstraction
  - ==**Fairness**==: how equitably resources are distributed across apps
- ==**Portability**==: how much an app must change when HW changes
  - must plan for HW that doesn't exist yet
  - the **abstract machine interface** stays the same
  - only the **hardware abstraction layer** changes
- ==**Reliability**==: the system does what it is supposed to do
  - ==**availability**==, from **MTTF** (mean time to failure) and **MTTR** (mean time to repair):

    $$
    \frac{\text{MTTF}}{\text{MTTF} + \text{MTTR}}
    $$

- ==**Security**==: keep expected functionality in face of attacks
  - ==**integrity**==: an attacker can't compromise the computer's operation
  - ==**privacy**==: stored data is accessible only to authorized users
- ==**Performance**==: meet users' and admins' expectations in:
  - ==**response time**==: how long a task takes
  - ==**throughput**==: rate at which a group of tasks completes
  - ==**predictability**==: do the metrics stay constant over time?

> [!NOTE]
>
> **Q. What’s the user goals and system goals to design an operating system** *(review list)*
>
> - **User goals**: reliability, security, performance
>   - easy to use & learn
> - **System goals**: low overhead, fairness, portability, reliability
>   - easy to design, implement & maintain

## 5. OS in the Age of AI

- AI compute demand: **10× every 18 months**
- Moore's law: **2× every 18 months**
- Filling the growing gap adds complexity:
  1. **specialized processors** (GPUs): not enough alone
  2. **from servers to pods** of many linked machines
- **Scale, hardware and application changes → the OS will change.**
