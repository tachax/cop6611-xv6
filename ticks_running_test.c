#include "types.h"
#include "stat.h"
#include "user.h"

#define STDOUT 1
#define BUSY_TICKS 20            // ticks a process spins to accumulate running time
#define PARENT_WAIT_TICKS 40     // parent sleeps while the child spins; must exceed BUSY_TICKS
#define CHILD_SLEEP_TICKS 1000   // child stays alive (sleeping) until killed
#define NONEXISTENT_PID 99999    // pid that never appears in the process table


void
burnTicks(int tickCount)
{
  int startTick = uptime();
  while(uptime() - startTick < tickCount)
    ;
}

// 1. Introduces a syscall, ticks_running(), which takes a single argument.
int
main(int argc, char *argv[])
{
  int childPid;

  // 2. Correctly returns the time scheduled for the calling process (with pid returned by getpid()).
  burnTicks(BUSY_TICKS);
  printf(STDOUT, "Self (pid %d): %d ticks\n", getpid(), ticks_running(getpid()));

  // 3. Correctly returns the time scheduled for any process id.
  childPid = fork();
  if(childPid == 0){
    burnTicks(BUSY_TICKS);
    sleep(CHILD_SLEEP_TICKS);
    exit();
  }
  sleep(PARENT_WAIT_TICKS);
  printf(STDOUT, "Other (pid %d): %d ticks\n", childPid, ticks_running(childPid));
  kill(childPid);
  wait();

  // 4. Correctly returns 0 for an unscheduled process.
  childPid = fork();
  if(childPid == 0)
    exit();
  printf(STDOUT, "Unscheduled (pid %d): %d ticks\n", childPid, ticks_running(childPid));
  wait();

  // 5. Correctly returns -1 for a process that does not exist.
  printf(STDOUT, "Nonexistent (pid %d): %d\n", NONEXISTENT_PID, ticks_running(NONEXISTENT_PID));

  exit();
}
