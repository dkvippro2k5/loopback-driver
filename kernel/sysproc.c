#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"

extern struct proc proc[NPROC];

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0;  // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if(t == SBRK_EAGER || n < 0) {
    if(growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if(addr + n < addr)
      return -1;
    if(addr + n > TRAPFRAME)
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if(n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(killed(myproc())){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}



// syscall handler
uint64
sys_hello(void)
{
  struct proc *p = myproc();
  printf("I'm kernel\n");
  printf("kernel: hello() called by pid %d (running in kernel)\n", p->pid);
  return 0;
}

// syscall: allocate kernel memory
uint64
sys_alloc(void)
{
    char *mem = kalloc(); // cấp phát 1 trang (4096 bytes)
    if(mem == 0){
        printf("kernel: alloc() failed - out of memory\n");
        return -1;
    }

    printf("kernel: alloc() allocated memory at %p\n", mem);
    return (uint64)mem; // trả địa chỉ vùng nhớ về user (chỉ để in, không dùng)
}

uint64
sys_ps(void)
{
    struct proc *p;
    printf("PID\tSTATE\t\tNAME\n");
    for(p=proc; p<&proc[NPROC]; p++){
        if(p->state != UNUSED) {
          printf("%d\t", p->pid);
          switch(p->state){
            case SLEEPING: printf("SLEEPING\t"); break;
            case RUNNING: printf("RUNNING\t"); break;
            case RUNNABLE: printf("RUNNABLE\t"); break;
            default: printf("OTHER\t"); break;
          }
          printf("%s\n", p-> name);
        }
    }
    return 0;
}

uint64
sys_sleep(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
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

