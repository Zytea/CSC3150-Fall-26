### L1 Intro

[1.1]{.n} **OS**: SW la. btw. apps & HW → VM conv. ; [referee]{.c} (isolation→P&dual m, share.→sched, commu.→IPC) / [illusionist]{.c} (virtualization) / [glue]{.c} (common services)

[1.2]{.n} **4 tasks**: [P]{.c}: create, del & sched & sus., res. & sync, com., deadlock / [mem]{.c}: track, move i/o & allocate, free / [storage]{.c}: FS, map & free space, allo., d sched / [I/O]{.c}: buffering, caching, spooling & drivers

[1.3]{.n} **Eval**: overhead, fair., porta., **relia**., security, perf.

[1.4]{.n} **Design**: policy (what) ⊥ mech. (how) → flexible

### L2 OS Concepts

[2.3]{.n} **Hypervisor** (illu.) btw. OSs & HW(1)/OS(2)

[2.4]{.n} **Addr space** = access. ~ + state: code / static data / heap↑ / stack (1 per T; paras, temporary vars, return PCs)↓; unmapped → fault

[2.5]{.n} **Multipro.**: Ps in mem, switch when one waits → utilization↑; **~task.**: + timer → response↓

[2.6]{.n} **Dual mode** ([HW]{.r}): [kernel(0) full]{.r} (set `satp`, disable interrupts, direct HW, halt) [/ user(1) privileged instr fault]{.r}; [**+**]{.g}[ iso. (]{.g}[[app protection]{.r}]{.g}[) & control (timer); ]{.g}[**−**]{.g}[ switches overhead (translation); indirect, HW checks]{.g}

[2.7]{.n} **B&B** (1 pair per P): [load time]{.c}: relocating loader rewrites (Base ≤ addr < Bound) & [run time]{.c}: ∀user fetch, load, store: (virtual < ~); [**+**]{.g}[ own addr 0, switch reloads 2 regs ]{.g}[**−**]{.g}[ external frag., sharing hard]{.g}

[2.8]{.n} **3 transfers** (user → kernel, unpro.):  [kernel entered: ]{.g}[`open`]{.g}[, NULL deref ✅ / int overflow ❌/ ]{.g}[`fread` ]{.g}[(buffer empty), ]{.g}[`malloc`]{.g}[ (heap full) maybe ]{.g}

|  | from | sync | requested | back to |
|---|---|---|---|---|
| syscall | P | ✅ | ✅ | after it |
| interrupt | device | ❌ | ❌ | next instr |
| trap | P | ✅ | ❌ | same instr / kill |

[2.8.0]{.n} [**Mode Switch** ]{.r}([kernel entry]{.r}, HW, atomic step; only to OS handlers, never a user addr): num $i$ → IVT entry $i$ (handler addr) → save uPC `sepc`, mode, cause `scause` → kernel mode, interrupts off → jump `stvec` → handler: save regs, handle, restore → `sret`; [saved by ]{.g}[[HW]{.c}]{.g}[: uPC, mode, i / ]{.g}[[handler]{.c}]{.g}[: GPRs, flags on kernel stack / ]{.g}[[None]{.c}]{.g}[: stack, mem]{.g}

[2.8.1]{.n} **Syscall**: library puts ID `a7`, args `a0:5` → `ecall` → kernel entry [(1 IVT entry)]{.r} → syscall table (SW): `a7` → kernel function → copy args in, check, run → result `a0`, `sepc` + 4; error → −1, `errno` [**API**]{.g}[ (lib, user mode): N syscalls; ]{.g}[**+**]{.g}[ porta. (POSIX), simp., effici. (fewer~)]{.g}

[2.8.2]{.n} **Interrupt**: device signals, HW checks after each instr → kernel entry[ (IVT~ per line)]{.r}; **usages:** I/O done (waiter → ready) & timer → preemption; handler: interrupted T's kernel stack, no new T

2.8.2.1 I/O: [polling]{.c}: CPU keeps reading a device’s status register [**+**]{.g}[ short waits ]{.g}[**–**]{.g}[ busy ~]{.g} / [inter.‑driven]{.c}: controller fills buffer till **full → 1 interrupt** → CPU copies / [DMA]{.c}: OS sets addr & count → controller copies block → **1 interrupt per block**; [controller masks lines, picks highest priority with preemption]{.g}

[2.8.3]{.n} **Trap/excep**: fails→([per type]{.r})→ fixed: rerun/kill; precise: all before it done, none from it on

[2.9]{.n} **Boot**: firmware in ROM at fixed addr (RAM volatile & empty) → boot manager (choice of OS) → kernel (mem, devices, IVT) → first P → user mode

### L3 Threads & Processes

[3.1]{.n} **Kernel**: [monolithic]{.c} (UNIX) / [layered]{.c} (modularity): uses lower layers only [**+**]{.g}[ easy build & debug ]{.g}[**−**]{.g}[ hard to define, slow]{.g} / [microkernel]{.c}: kernel = IPC, basic mem & sched; rest = user Ps [**+**]{.g}[ extend (main), port, relia., secure ]{.g}[**−**]{.g}[ message overhead]{.g}

[3.3]{.n} **Concurrency** (overlap; 1 core) $⊇$ **parallelism** (instant); [hyperT (Ts with own regs share 1 core) ]{.g}

[3.3.1 ]{.n}**Multicore:** [**+**]{.g}[ throughput, sharing, relia.  ]{.g}[**−**]{.g}[ lock contention, cache ping‑pong, load imba., Amdahl]{.g}

| [3.5]{.n} | **P**: [addr space + Ts + resources (]{.r}fd table[); ]{.r}program passive, P active | **T**: [execution context]{.r}: [CPU]{.c} (PC, GPRs, ~flags) & [Mem]{.c} (2 stacks,  ~ state (TLS)) |
|---|---|---|
| block | PCB: PID, state, priority, regs, uPC, CPU time, B&B, files | TCB: meta (ID, state, priority), 3 regs |
| create | `fork` (+ `exec`): PCB, addr space, fd table | [`~_create`]{.r}: TCB + stack |
| end & reap | `exit` in any T, `main` returns; parent `wait`s, zombie till then | [`~_exit`]{.r}, start function returns; [`~_join`]{.r} |
| sched | kernel | ~ (SCS) / library (PCS) |
| switch | [**+** ]{.g}regs + B&B (`satp`) | [**−** ]{.g}regs only |
| shares | open files (offset) after `fork` | code, static data, heap, fds |
| [**+**]{.g} | isolation (crash, fewer races) | responsive, sharing, cheap, scalable; [guard page at stack end]{.g} |

[3.6]{.n} **PCB Lifecycle**: [create]{.c} (fill → ready) / [switch]{.c} (s&l) / [stat.]{.c} (move) / [accounting]{.c} (time) / [exit]{.c} (free & reap)

[3.7]{.n} **States** (P & T alike): after **create** either runs first; [hung up (outside: Ctrl‑Z, swap‑out → till resumed)]{.g}

<img src="../lec/assets/cp-states.png" style="width:100%">

[3.8]{.n} **P sched**: [long‑term]{.c} (job): admits Ps → degree of multipro. / [medium‑]{.c}: swap out & in / [short‑]{.c} (CPU): ready → running, very often → fast;[ ]{.g}[**queues**]{.g}[: job (all Ps), ready, device; ]{.g}[**leave CPU:**]{.g}[ time slice → ready / I/O, fork, wait for interrupt → wait till ready]{.g}

[3.9]{.n} **T sched** = T models (lib map): [many‑to‑one ]{.c}[**+**]{.g}[ fast switch, cheap create, pree. (timer signal)]{.g} / [o2o]{.c} (Linux, Windows) [**+**]{.g}[ blocks only itself, parallel]{.g} / [m2m]{.c} [**+**]{.g}[ as many kernel Ts as useful ]{.g}[**−**]{.g}[ hard to impl.]{.g}

[3.10]{.n} [**Context switch**]{.r} (more state↓, HW reg sets↑): kernel entry → ~ stack (uSP untrusted; T can sleep mid‑syscall) → save CPU states (regs, uPC,B&B (`satp`)) to P/TCB → queue → sched picks → load → `sret`;

[3.11]{.n} **Data scope** (1 copy per owner, seen & alive within it): [local]{.c}: per call / [TLS]{.c} (static, `__thread`): per T / [static data]{.c} (globals): per P 

[4.9]{.n} **pTs** ([`main`]{.g}[ returns ≠ ]{.g}[`pT_exit`]{.g}[ in ]{.g}[`~`]{.g}[: only ]{.g}[`~`]{.g}[ ends]{.g}):

| param | why |
|---|---|
| [`p~_t *thread`]{.r} | [ return error code → ID via p*]{.r} |
| [`void *arg`]{.r} | [o~any type; many values → struct ]{.r} |
| [`p~_exit(void *)`]{.r} | [any type; not stack (heap / static)]{.r} |
| [`p~_join(void **)`]{.r} | [out‑param for that ]{.r}[`void *`]{.r} |

### L4 Processes

[4.3]{.n} **Creation options**: [resources]{.c}: all, subset (UNIX: files), none & [execution]{.c}: concur., parent waits 

[4.4]{.n} **Shell** (`ls`): `fork` → child sets redirection, pipes → `exec` → `exit` & parent `wait`s → prompt;[ ]{.g}[`&`]{.g}[: no wait / ]{.g}[`cd`]{.g}[: no fork / ]{.g}[`exec`]{.g}[ fails → child must ]{.g}[`exit`]{.g}

[4.5]{.n} **`fork`** ([parent ← child’s PID, child ← 0]{.r}, error < 0) **vs** **`exec`** (returns only on error); [**COW of** ]{.g}[**`fork`**]{.g}[: pages shared read‑only → write traps → copy; page tables still copied: time ∝ mem]{.g}

|  | [`fork`]{.y} child | after [`exec`]{.y} |
|---|---|---|
| PID | new | same |
| mem, `FILE`&buffer | copied | Replaced; unflush lost |
| Ts | 1 | 1, rest die |
| fds, CWD | copied | kept |
| handlers | copied | caught → default |

[4.7]{.n} **`wait(&status)`** [(blocks till any child ends → its PID, −1: none]{.r}); kernel fills `status`: `WIFEXITED` → `WEXITSTATUS`, `WIFSIGNALED/STOP` → `WTERMSIG`; 

`waitpid(pid, &s, WNOHANG)`: no block

[4.6]{.n} **Signals** (default: end; `SIGTSTP` (Ctrl‑Z)&`SIGSTOP`): Ctrl‑C `SIGINT`, `kill` `SIGTERM`; uncatchable: `SIGKILL (-9)`, `SIGSTOP`; multi‑T: [synchronous]{.c} (`SIGSEGV`) → the cause T & [to the P]{.c} (`kill`) → any T not blocking it

[4.8]{.n} **Zombie** (exited, not yet waited; PCB): ends by `wait` or parent’s exit, survives `SIGKILL` & **orphan** (parent exited first): adopted by `init` or a subreaper

### L5 Files

[5.1]{.n} **File abstraction** ([hides where & how data is stored; ]{.r}[`o`]{.r}[, ]{.r}[`r`]{.r}[, ]{.r}[`w`]{.r}[, ]{.r}[`c, ioctl`]{.r}): [programmers]{.c}[: simple, 1 iface for disks, bash, IPC & ]{.r}[OS designers]{.c}[: kernelprotection, FS, drivers, devices change w/o changing apps]{.r}

[5.2]{.n} **Layers**: `FILE *`→ fd (P’s fd table) → open fd (kernel: offset, file stat; per o; freed at last `close`) → file; [access: sequential / direct (]{.g}[`lseek`]{.g}[); ]{.g}[`fopen`]{.g}[: ]{.g}[`r`]{.g}[/]{.g}[`w`]{.g}[ truncates / ]{.g}[`a`]{.g}[ app.;]{.g} [permission = mode & ~umask]{.g}

[5.4]{.n} **Buffer** (data in transit, may 1 copy; use: batch small I/O [**−**]{.g}[ delay, lost on crash]{.g}) & **cache** (faster level of copy data; use: re‑read [**−**]{.g}[ small → replacement]{.g}): [kernel’s disk blocks (page cache; both)]{.g}

[5.5]{.n} **I/O calls**: [blocking]{.c} (sync): returns when done / [non‑blocking]{.c}: ~ at once / [async]{.c}: ~, kernel signals completion; `r/w` block by default (`O_NONBLOCK`)

| [5.3]{.n} | High-level IO(streams) | low |
|---|---|---|
| API | [C library, ]{.r}[`FILE *`]{.r} | [syscalls, fd]{.r} |
| calls | `fopen`, `fread` | `~`, `~` |
| buffer | [user space]{.r} | [none: 1 syscall each]{.r} |
| copies | 2: via `FILE` buffer | 1: kernel → array |
| + | [fewer syscalls, format.]{.r} | [direct control, any fd]{.r} |

[5.6]{.n} **fd**: [`open`]{.r}[ → lowest unused]{.r}[, −1 + ]{.g}[`errno`]{.g}; 0, 1, 2 inherited; checks only at `open`; `dup2(old, new)`: `new` → `old`’s description, closes `new` first

[5.7]{.n} **`read`** (bytes ≤ n, 0 = EOF, −1 error; <: EOF / terminal: 1 line / pipe, socket): [`ecall`]{.g}[ → fd → d → offset → page cached, or driver starts devi., T blocks → DMA, interrupt: T ready → copy, offset+, ]{.g}[`sret`]{.g}

[5.8]{.n} **`printf`**: `FILE` buffer → flush → `write(1, …)`; a line goes to fd 1’s target at its flush; flush: [[terminal]{.c}]{.r}[ at ]{.r}[`\n`]{.r}[ / ]{.r}[[file, pipe]{.c}]{.r}[ when full / ]{.r}[[`stderr (`]{.c}]{.r}`fflush`, `fclose`, `exit`[[`)`]{.c}]{.r}[ at once]{.r}; lost: `_exit`, `exec`, crash;

[5.9]{.n} **Sharing**: child’s `dup2` ≠ parent’s, shares ofd:

| 2 fds by | d | offset | `AAAA`, `BB` |
|---|---|---|---|
| `fork / dup2` | 1 | shared | `AAAABB` |
| 2 `open`s | 2 | own | `BBAA` |

### L6 Sockets & Pipes

[6.1]{.n} **IPC** (cooperating Ps): [shared mem]{.c}: syscalls only at setup, fastest & [message passing]{.c}: `send`, `receive` via kernel, distributed; to P (direct) / mailbox (in~); each blocking / non‑~ (null): 4 [both ~ = rendezvous]{.g}

[6.2]{.n} **2 unrelated Ps, 1 machine**: [pipe]{.c}[ ❌: no name, fds reach related~ / ]{.r}[socket]{.c}[: UNIX domain / ]{.r}[`localh.`]{.r}[ / ]{.r}[shared mem]{.c}[: ]{.r}[`shm_open`]{.r}[ + ]{.r}[`mmap`]{.r}[, sync themselves]{.r}

[6.3]{.n} **Pipe** (`pipe(fd)`: 1‑way kernel queue, w `fd[1]` → r `fd[0]`): [ordinary]{.c} / [named (FIFO)]{.c}: any Ps; [`read`]{.r}[: empty → blocks, all writers closed → rest, then 0; ]{.r}[`write`]{.r}[: full → blocks, all readers closed → ]{.r}[`SIGPIPE`]{.r}; `pipe` before `fork`, each closes unused ends (else no EOF); [`a | b`]{.g}[: ]{.g}[`pipe`]{.g}[ → ]{.g}[`fork`]{.g}[ ×2 → close → ]{.g}[`dup2`]{.g}[ → ]{.g}[`exec`]{.g}

[6.4]{.n} **Socket** (endpoint = fd + 2 queues, named by IP + port;[ ]{.g}[[TCP]{.c}]{.g}[ ]{.g}[`SOCK_STREAM`]{.g}[ & ]{.g}[[UDP]{.c}]{.g}[ ]{.g}[`SOCK_DGRAM`]{.g}[): TCP: reliable, in order, byte stream; ]{.g}[`read`]{.g}[ blocks if empty, returns what arrived → loop, 0 = peer closed; ]{.g}[`write`]{.g}[ returns once in send buffer ≠ delivered]{.g}; connection 5‑tuple: src/dst IP/port, proto.; `127.0.0.1` loopback

[6.5]{.n} **TCP**: [server]{.c}: [`socket`]{.r}[ → ]{.r}[`bind`]{.r}[ → ]{.r}[`listen`]{.r}[ → ]{.r}[`accept`]{.r}[ (blocks; new fd per client, same port) → ]{.r}[`r/w`]{.r}[ ]{.r}[`write`]{.r}[ → ]{.r}[`close`]{.r} & [client]{.c}: [`socket`]{.r}[ → ]{.r}[`connect`]{.r}[ → ]{.r}[`w/r`]{.r}[ → ]{.r}[`~`]{.r}; n client: `accept` n×; `socket`, `bind`, `listen` 1×; `connect` 0×

| **Server** | at once | protected | closes conn |
|---|---|---|---|
| serial | 1 | ❌ | server |
| `fork` + (no) `wait` | (all) 1 | ✅ | child, parent |
| T (pool) | All (pool) | ❌ | that T only |

[6.6.1]{.n} **Closing**: after `fork`: child closes server socket (skip: fine, exits) & parent closes conn (skip: 1 fd leaked per client); [T: never closes server socket]{.y}; 

[6.7]{.n} **T pool** (Ts made in advance wait for tasks): [**+**]{.g}[ no create cost per request, bounds # Ts, task apart from how it runs ]{.g}[**−**]{.g}[ queue‑lock contention; worker: ]{.g}[`while`]{.g}[ no task → ]{.g}[`wait`]{.g}[, take, run outside lock]{.g}

### L7 Concurrency

[7.1]{.n} **Race condition**: [result depends on the order Ts access shared data (]{.r}local if addr share[)]{.r}; [[2 Ts ]{.r}]{.g}[[`count++`]{.r}]{.g}[[ (l, add, s): both load 0 → 1 < 2]{.r}]{.g}; [$k Ts×M→[2,kM]$]{.y} (2: T1 l 0 → T2 M−1 times → T1 s 1 → T2 l 1 → T1 rest → T2 s 2); values: each T keeps its own order, try each read in every gap of the other's writes

[7.2]{.n} **Lock** (guards a critical section: code 1 T runs at once; `acquire` waits, `release` by preempt. holder): [stops overlap, not order]{.r}; 1 lock per shared struct, ∀ access takes it; [kernel multiT (~/user Ts in syscalls)]{.g} 

[7.3]{.n} **Atomic op**: ✅ aligned word load, store & ❌ `i = i + 1`, array copy, `double` store on 32‑bit

[7.4]{.n} **Too much milk** (ls atomic, goal: ≤ 1 buys & some buys): [Peterson]{.c}:  [**−**]{.g}[seq. consistency, busy‑waits]{.g}/[ lock]{.c}

[7.5]{.n} [**Bug check**]{.r} (name it, 2 Ts' interleaving, fix): [**deadlock**]{.c} → 13.4 / [**liveness**]{.c}: starvation, busy‑wait/spin, lock kept on early return

[7.5.1]{.n} **Atomicity violation** (ops that must be atomic interleave): RMW / check & use outside 1 lock: T1, T2 both read, both write → 1 lost → 1 lock around all, every access; `if` or 2 loops around `wait`: other T ran 1st → cond. false → 1 `while` on the whole cond.

[7.5.2]{.n} **Order violation** (A must run before B, nothing enforces it): use before init; [**missed wakeup**]{.c}: `signal` before `wait` or between check & sleep (CV has no value) / to the wrong kind (1 CV, 2 kinds) → B `while`‑waits on a state var A sets (`wait` releases m atomically); `broadcast` or 1 CV per kind

### L8 Locks & Semaphores

[8.1]{.n} **Atomic RMW** (HW; why: [user‑level sync on any # cores]{.r}, else [Peterson]{.c} or inter.-off): [test&set]{.c}: return old, set 1 / [swap]{.c} / [CAS]{.c}[`(a, old, new)`]{.g}[: write if ]{.g}[`*a == old`]{.g}[; add atom.: ]{.g}[`do { old = *p; } while (!CAS(p, old, old+n))`]{.g}`;`

[8.2]{.n} **Lock impl.** (atomic check + wait; missed wakeup: release btw. check & sleep → sleep →1 atomic step):

| lock (atomic by) | waiter | user | multicore |
|---|---|---|---|
| interrupts off | sleeps | ❌ | ❌ |
| test&set spin | spins | ✅ | ✅ |
| test&set guard | sleeps | ❌ | ✅ |
| test&set futex | sleeps | ✅ | ✅ |

[8.2.1]{.n} **Interrupts off**: [`Acquire`]{.g}[: off →{if BUSY:enqueue, sleep (next T turns on), else ]{.g}[`BUSY`]{.g}[}→ on & ]{.g}[`Release`]{.g}[: off →{if waiters: wake 1 (READY), else ]{.g}[`FREE`]{.g}[}→ on; maskable:deferred in critical & non‑: never(mem err)]{.g}

[8.2.2]{.n} **Spin**[ (]{.g}[`while (test&set(&lock));`]{.g}[)]{.g}: [**+**]{.g}[ short waits ]{.g}[**–**]{.g}[ unbdd busy‑~, cache ping‑pong]{.g} → [test&~]{.c} [`do {while (v);} while (t&s(&v))`]{.g} & [CAS]{.c} [`while (!CAS(l, 0, 1));`]{.g}: [write only when free]{.g}; [1 CPU: block & multicore: spin if wait < sleep + wake]{.y}

[8.2.3]{.n} **Guard**:  [while(]{.g}[`test&set(&guard`]{.g}[) and guard = 0; ]{.g}[`sleep`]{.g}[ & ]{.g}[`guard = 0`]{.g}[ atomic]{.g}

[8.2.4]{.n} **Futex** (`~_WAIT`: sleep if `*uaddr == v`; `~_WAKE`): [2‑state]{.c}: no syscall on free acquire [(]{.g}[`p~_mutex_lock:` ]{.g}[spin{f~(l, ~WAIT, 1)}) & {l = 0; f~(l, ~_WAKE, 1)})]{.g}, 1 per release & [3]{.c} (U free / L no sleeper / C maybe sleepers): [`return if CAS(l, U, L)`]{.g}[, else ]{.g}[`while (swap(l, C) != U) ~_WAIT(l, C)`]{.g}[; release wakes only if ]{.g}[`swap(l, U) == C`]{.g}[;]{.g} [woken ≠ cond. holds]{.y} → while

[8.3]{.n} **Semaphore** (int ≥ 0 + wait queue, unreadable; [`P()`]{.r}[ = ]{.r}[`wait` ]{.r}till > 0&[-1, ]{.r}[`V()`]{.r}[ = ]{.r}[`post = +1&wake`]{.r}); [initial ]{.g}[[1]{.c}]{.g}[: mutual exclu. / ]{.g}[[0]{.c}]{.g}[: ordering (A then B: A ]{.g}[`V()`]{.g}[, B ]{.g}[`P()`]{.g}[, 1 per arrow) / ]{.g}[[N]{.c}]{.g}[;]{.g} [btw. Ps: ]{.g}[[sem_open]{.c}]{.g}[ (]{.g}[[named]{.r}]{.g}[, outlives Ps till ]{.g}[`sem_unlink`]{.g}[; ]{.g}[`O_CREAT`]{.g}[ keeps an existing value) or ]{.g}[[sem_init]{.c}]{.g}[`(&s, 1, v)`]{.g}[ in shared mem]{.g}; [any T release/wait]{.y}; [$value=init+#V-#Pdone$]{.y}

[8.3.1]{.n} **Semaphore code** (1 per constraint, values): [each T ]{.r}[`P`]{.r}[s what it uses, ]{.r}[`V`]{.r}[s what it makes]{.r} (asymmetry: `put` P empty V full); [`P`]{.r}[(units) before ]{.r}[`P`]{.r}[(mutex)]{.r} (else sleeps holding it → deadlock), `V`s any order; every unit given back on every path; [seats N, waiters M: P(seats) P(waiters) order V(waiters) eat V(seats); C after A & B: 2 sems at 0, C does 2 Ps]{.g}

[8.4]{.n} [**Bounded buffer**]{.r} ([`empty`]{.r}[ N, ]{.r}[`full`]{.r}[ 0, ]{.r}[`m`]{.r}):

void put(Item x) {  wait(empty); lock(m); [order|deadlock]{.r}  [buf[tail] = x; tail = (tail+1) % N;]{.y}  unlock(m); signal(full);[no order]{.r} }Item get() { Item x;  wait(full); lock(m);  [x = buf[head]; head = (head+1) % N;]{.y}  unlock(m); signal(empty); return x; }

### L9 Monitors

[9.1]{.n} **Monitor** = lock (mut.) + N CVs (sche. Cons.); [why: ]{.g}[`P()`]{.g}[ within sleeps holding lock & CV ]{.g}[`wait`]{.g}[ releases it]{.g}

[9.2]{.n} **CV** ([atomic;]{.r} Ts waiting within & hold lock): [`wait(cv, lock)`]{.c}: release + sleep, re‑acquire before return / [`signal(cv)`]{.c}: wake 1 / [`broadcast(cv)`]{.c}: wake all ; [no value]{.r}: `signal` w/o waiter lost → wait on state vars

[9.3]{.n} **Mesa** (most OS) & **Hoare**: [T1 ]{.g}[`A wait B`]{.g}[, T2 ]{.g}[`C signal D`]{.g}[→Mesa ACDB & Hoare ACBD]{.g}; sleep$≠$busy

|  | Mesa | Hoare |
|---|---|---|
| signaler | keeps lock & CPU | hands both to waiter |
| waiter | → ready queue | runs at once |
| check | `while`: [spurious wake]{.r} | `if`: still true |

[9.4]{.n} **Monitor code** (4 choices): [waits while]{.c} (rule per kind, on state) / [state]{.c} (its vars + waiting counts) / [CV]{.c} 1 per kind / [wake]{.c} after each change, kinds whose wait may end: 1 can go → `signal`, many → `broadcast`; {[`L → while (waits) wait(cv, m) → claim → U} → work → {L → give back → wake → U`]{.y}`}`

|  | waits while | wake |
|---|---|---|
| put / get | full / empty | `signal(n_e)` / `(n_f)` |
| barrier | `gen == generation` (gen: at arrival) | last: `count = 0; generation++; broadcast` |
| sem `P` / `V` | `v == 0; v--` | `V`: `v++; signal` |
| reader | `AW + WW > 0` | last out & `WW`: `signal` w |
| writer | `AW + AR > 0` | `WW`: `signal` w; WR: `broadcast` r |
| arrival | stall: `if (stalled + deck)` / deck: `while (n && (t || cur))` | in: `signal(stall)` / out: `signal(deck)` |
| dining `i` | a neighbour eats | after: test both; both forks at once → no deadlock, may starve |

[9.5]{.n} **RW order** & **policies**:  [w priority]{.c}: r starve / [r (]{.c}`AW > 0;~ + WR > 0`[)]{.c}/ [batch]{.c} (≤ K w, then r); [order (FIFO CVs): R's before 1st W together → each W alone → later R's together / r‑priority: active W → all R's → W's]{.g}

[9.6]{.n} **Build**: [CV from semaphores]{.c} (`s` = 0, waiters `n`): `wait`: `n++; release; P(s); acquire`, `signal`: `if (n > 0) { n--; V(s); }`, `broadcast`: `while` for `if`

### L10 Modern Concurrency

[10.1]{.n} **Parallel training**: [data]{.c}: model copies, AllReduce grad. / [model]{.c}: layers / [pipeline]{.c}: stages on minibat.; [PipeDream: ]{.g}[[1F1B]{.c}]{.g}[: alternate FB → always busy, grad. at once & ]{.g}[[weight stashing]{.c}]{.g}[: same version in FB]{.g}

[10.2]{.n} **DistServe**: [prefill]{.c} (compute, TTFT) & [decoding]{.c} (KV cache, mem, TPOT); [**-** ]{.c}colocated & coupling strat → de~ inter&intra-op; [$goodput/GPU=min(prefill,decode rps)/#GPUs$]{.y}; cost: KV‑c transfer

### L11 Scheduling

[11.1]{.n} **Sched** (short‑term: which T runs, when) at ❶–❹ (fig. 3.7); [[non‑preemptive]{.c}]{.g}[: ❶&❹ / ]{.g}[[preemptive]{.c}]{.g}[: all]{.g}; CPU & I/O bursts alternate: [I/O‑bound]{.c}: many short & [CPU‑bound]{.c}: few long

[11.2]{.n} **Criteria**: max [utilization]{.c} ([$busy/total$]{.y}) & [throughput]{.c}; min [turnaround]{.c} ([$finish-arrival$]{.y}) / [waiting]{.c} ([$turnaround-CPU-I/O$]{.y}) / [response]{.c} ([$first run-arrival$]{.y}); [fairness, predictability]{.g}

| [11.3]{.n} | picks | **+** | **−** |
|---|---|---|---|
| **FCFS** non | head, till blocks | simple | convoy: short behind long |
| **RR** pre | head, for q | response, fair | equal jobs all late |
| **SJF** non | least next burst | min avg waiting | needs future, starves |
| **SRTF** | least remaining, | ~ | ~ |
| **priority** | highest (either) | Impor. first | starve, inver. |

[11.3.1]{.n} **RR**: n jobs → [$1/n$]{.y} CPU, [$wait≤(n-1)q$]{.y}[; ]{.y}[$overhead=c/(q+c)$]{.y}; **q big**→response↓ ∞: FCFS/ **small** → throughput↓; turna. best when most bursts ≤ q; small q / SRTF let I/O jobs → disk busy

[11.3.2]{.n} **SJF** & **SRTF**: min avg waiting (SJF only if all arrive at once); predict [$τn+1=αtn+(1-α)τn$]{.y} [(α 0: τ₀ forever / 1: last burst); equal bursts → FCFS]{.g}

[11.3.3]{.n} **Priority**: **starvation** → [aging]{.c} (raise a waiter's priority) & [**inversion**]{.c} (L holds lock, H waits, M preempts L) → donation: holder runs at [max(own, donated)]{.y}, never a sum, along chains; release → back to own (+ donors on locks it still holds), [lock → highest waiter; 1 CPU, H spins → L never runs]{.g}

[11.4]{.n} **Charts** (re‑pick at each [arrival, finish, q end]{.r}; ties: arrival order): [RR]{.c} head runs min(q, left), unfinished → tail; same‑t arrival before it unless told / [SJF]{.c} CPU frees → shortest arrived / [SRTF]{.c} shortest remaining at each arrival & finish / [priority]{.c} highest, equals RR, higher arrival preempts

### L12 Fair Sharing

[12.1]{.n} **Multilevel queue** (P fixed in 1 queue by type: [**+**]{.g}[ low overhead ]{.g}[**−**]{.g}[ inflexible, can starve]{.g}): [foreground]{.c}: RR & [back~]{.c}: FCFS; btw.: fixed priority or time slices

[12.2]{.n} **MLFQ** (learns job type from behavior): new → top; whole q used → down 1 (longer q) / blocks first → stays; higher queue preempts;[ ]{.g}[[+ interactive: short bursts stay high → fast response]{.r}]{.g}[ / ]{.g}[[− no boost → bottom starves → periodic boost; gaming: I/O or yield just before q ends → count budget across yields]{.r}]{.g}

[12.2.1]{.n} [**Trace**]{.r} (each tick): arrivals → top, I/O done → own queue → q used up → tail of next queue down → highest non‑empty queue's head runs, preempts lower; [state: preempted keeps place & rest of q; after I/O: new q]{.r}; [$waiting=finish-arrival-CPU-I/O$]{.y}

[12.3]{.n} **Max‑min** (water‑filling): [$f=C/n$]{.y} → demand < f gets it, leaves, C −= it → repeat; rest get f; weight: [$∑min(ri,fwi)=C$]{.y}; work‑conserv.: never idle with ~

[12.4]{.n} **Fair schedulers** (WFQ: [$dV/dt=C/N(t)$]{.y}[, ]{.y}[$F=max(V(a),Fprev)+L/w$]{.y}; EEVDF in Linux ≥ 6.6):

|  | picks | lag |
|---|---|---|
| lottery | random ticket: [share ]{.y}[$Ni/N$]{.y}; ≥ 1 each: no starvation | O(√n)q |
| WFQ | smallest finish F in GPS | O(n)q |
| EEVDF | smallest eligible F (start ≤ V(t)) | O(1)q |
| RR | in turn | O(n)q |
| CFS | least vruntime (RBT); sleepers first |  |

### L13 Real‑Time & Deadlocks

[13.1]{.n} **Real‑time** (predictable, not fast): [hard]{.c} all deadlines / [soft]{.c} high probability; [EDF]{.c} (closest absolute deadline, dynamic, preemptive): feasible if [$∑Ci/Di≤1$]{.y}, over → cascading misses / [RMS]{.c} (shorter period first, fixed): sure if [$U=∑Ci/Pi≤n(21/n-1)$]{.y}, above → draw it; [LLF/DM]{.g}

[13.1.1]{.n} **RT charts** (each release & finish): [EDF]{.c} closest deadline runs, next [$D+P$]{.y} / [RMS]{.c} release preempts lower at once; unfinished at its deadline → missed

[13.2]{.n} **Multicore**: [per‑core queues]{.c}[ ]{.g}[**+**]{.g}[ no locking, affinity (warm cache)]{.g} & [shared queue]{.c} [**+**]{.g}[ auto balancing (per‑core: migration)]{.g}; spin ok at a barrier

[13.3]{.n} **Pick & evaluate**: throughput → FCFS / response, I/O throughput → SRTF approx. / fairness → RR, lottery, EEVDF / deadlines → EDF / importance → priority; evaluate: deterministic modeling (fixed workload → exact numbers) / queueing (Little: [$n=λW$]{.y}) / simulation / implementation

[13.4]{.n} **Deadlock** (circular waiting, needs outside help) ⇒ **starvation** (can end); needs 4; in code, T blocks holding what its waker needs: locks in opposite orders / `P`(units) holding the mutex / `wait`(cv) holding another lock; [alone not enough: lock order (CV waits), preemption (keeps locks)]{.g}

| condition | broken by |
|---|---|
| mutual exclusion | no sharing |
| hold and wait | request all at start, atomically; `P`(units) before the mutex |
| no preemption | preempt resources |
| circular wait | 1 global order (name / addr) |

[13.5]{.n} **RAG** (resource-allocation graph): [○ P/T, □ type, dot = instance; request P → R, assignment R → P; no cycle → no deadlock; cycle + single instances → deadlock; several instances → maybe: run detection]{.r}

<img src="../lec/assets/cp-rag.png" style="width:62%">

[13.6]{.n} **Handle**: [prevention]{.c} break 1 / [avoidance]{.c} grant only if safe / [detection]{.c} & recovery: abort 1 T on the cycle → its resources to the next → show who finishes; preempt + roll back / [ostrich]{.c} ignore

[13.6.0]{.n} [**Scan**]{.r}: [$Avail=total-∑Alloc$]{.y}; a T with [[Request]{.c}]{.y}[ (detection) /]{.y} [$Need=Max-Alloc$]{.y} [(Banker's) ≤ Avail]{.y} → remove it, Avail += its Alloc; a pass w/o removal → stop; left: deadlocked / unsafe; removal order = safe sequence (safe: all can finish even asking Max)

[13.6.1]{.n} **Banker's request**: [> Need → error / > Avail → wait / pretend (Avail −, Need −, Alloc +) → scan]{.y}: safe → grant, unsafe → undo, wait; [unsafe ≠ deadlocked]{.r} (finish w/o asking Max); [safe ≠ all ~ (loops)]{.g}; 1 type, n Ts, max m each: [$n(m-1)<R$]{.y} → deadlock‑free

### L14 Modern Scheduling

[14.1]{.n} **Cluster schedulers**: [cen.]{.c} **+** good placement / [dist.]{.c} **+** fast/[hybrid]{.c}: split workload, each part gets one

[14.2]{.n} **Systems**: [Firmament]{.c}: min‑cost flow (task → machine): min total, not each task’s cheapest / [Gandiva]{.c}: time‑slicing (suspend at minibatch end), migrate, pack; GPU util↑ ≠ throughput↑ / [Synergy]{.c}: CPU, mem by profile, GPU fixed
