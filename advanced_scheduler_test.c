#include "types.h"
#include "stat.h"
#include "user.h"
#include "param.h"

#define STDOUT 1
#define LOWEST_PRIORITY (NUM_PRIORITIES - 1)
#define CHILDREN_PER_LEVEL 2     // two per level, so round robin is visible
#define WORK_UNITS 8             // ticks of work per child, one letter each
#define START_DELAY_TICKS 10     // all children start on the same tick
#define LONG_QUANTUM 4           // second run, to show the quantum's effect
#define NUM_QUANTUM_ROUNDS 2     // timeline runs: DEFAULT_QUANTUM, then LONG_QUANTUM
#define SETTLE_TICKS 5           // parent sleeps so a child can exit (zombie)
#define NONEXISTENT_PID 99999    // pid that never appears in the process table

void
burnTicks(int tickCount)
{
  int startTick = uptime();
  while(uptime() - startTick < tickCount)
    ;
}

int
main(int argc, char *argv[])
{
  int roundQuantums[NUM_QUANTUM_ROUNDS] = {DEFAULT_QUANTUM, LONG_QUANTUM};
  int setResult, tooHighResult, tooLowResult;
  int childPid, level, childIndex, round, startTick, i;
  char childLetter;

  // 1. Starting priority
  printf(STDOUT, "Self (pid %d): priority %d\n", getpid(), get_sched_priority(getpid()));

  // 2. Valid and invalid priorities
  setResult = set_sched_priority(HIGHEST_PRIORITY);
  printf(STDOUT, "Set priority %d: %d (now %d)\n", HIGHEST_PRIORITY, setResult, get_sched_priority(getpid()));
  tooLowResult = set_sched_priority(HIGHEST_PRIORITY - 1);
  tooHighResult = set_sched_priority(NUM_PRIORITIES);
  printf(STDOUT, "Set priority %d and %d: %d %d (still %d)\n", HIGHEST_PRIORITY - 1, NUM_PRIORITIES, tooLowResult, tooHighResult, get_sched_priority(getpid()));

  // 3. A forked child inherits its parent's priority
  set_sched_priority(LOWEST_PRIORITY);
  childPid = fork();
  if(childPid == 0){
    burnTicks(SETTLE_TICKS);
    exit();
  }
  printf(STDOUT, "Child (pid %d) of a priority %d parent: priority %d\n", childPid, LOWEST_PRIORITY, get_sched_priority(childPid));
  wait();
  set_sched_priority(DEFAULT_PRIORITY);

  // 4. Finished child
  childPid = fork();
  if(childPid == 0)
    exit();
  sleep(SETTLE_TICKS);
  printf(STDOUT, "Finished (pid %d): %d\n", childPid, get_sched_priority(childPid));
  wait();

  // 5. Process that does not exist
  printf(STDOUT, "Nonexistent (pid %d): %d\n", NONEXISTENT_PID, get_sched_priority(NONEXISTENT_PID));

  // 6. Valid and invalid quantums
  printf(STDOUT, "Set quantum %d: %d\n", MIN_QUANTUM - 1, set_sched_quantum(MIN_QUANTUM - 1));
  printf(STDOUT, "Set quantum %d: %d\n", DEFAULT_QUANTUM, set_sched_quantum(DEFAULT_QUANTUM));

  // 7. Timeline: each child prints its letter once per tick of work
  for(level = HIGHEST_PRIORITY; level <= LOWEST_PRIORITY; level++){
    for(childIndex = 0; childIndex < CHILDREN_PER_LEVEL; childIndex++)
      printf(STDOUT, "%c", 'A' + level * CHILDREN_PER_LEVEL + childIndex);
    printf(STDOUT, "=priority %d  ", level);
  }
  printf(STDOUT, "\n");

  for(round = 0; round < NUM_QUANTUM_ROUNDS; round++){
    set_sched_quantum(roundQuantums[round]);
    printf(STDOUT, "Quantum %d: ", roundQuantums[round]);
    startTick = uptime() + START_DELAY_TICKS;

    for(level = LOWEST_PRIORITY; level >= HIGHEST_PRIORITY; level--){
      for(childIndex = 0; childIndex < CHILDREN_PER_LEVEL; childIndex++){
        childLetter = 'A' + level * CHILDREN_PER_LEVEL + childIndex;
        if(fork() == 0){
          set_sched_priority(level);
          while(uptime() < startTick)
            sleep(1);
          for(i = 0; i < WORK_UNITS; i++){
            burnTicks(1);
            printf(STDOUT, "%c", childLetter);
          }
          exit();
        }
      }
    }

    for(i = 0; i < NUM_PRIORITIES * CHILDREN_PER_LEVEL; i++)
      wait();
    printf(STDOUT, "\n");
  }

  set_sched_quantum(DEFAULT_QUANTUM);
  exit();
}
