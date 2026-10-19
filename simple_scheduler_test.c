#include "types.h"
#include "stat.h"
#include "user.h"
#include "param.h"

#define STDOUT 1
#define NUM_CHILDREN 5           // children forked to show scheduling order
#define CHILD_WORK_TICKS 10      // equal work per child, so only the scheduler sets the order
#define SETTLE_TICKS 5           // parent sleeps so a child can run and exit (zombie)
#define NONEXISTENT_PID 99999    // pid that never appears in the process table

void
burnTicks(int tickCount)
{
  int startTick = uptime();
  while(uptime() - startTick < tickCount)
    ;
}

// Run firstCommand, wait to finish, and print how many ticks it took.
void
runAndTime(char *commandLabel, char **firstCommand, char **secondCommand)
{
  int pipeFds[2];
  int startTick = uptime();

  printf(STDOUT, "$ %s\n", commandLabel);

  if(secondCommand == 0){
    if(fork() == 0){
      exec(firstCommand[0], firstCommand);
      printf(STDOUT, "exec %s failed\n", firstCommand[0]);
      exit();
    }
    wait();
  } else {
    pipe(pipeFds);
    if(fork() == 0){
      close(1);              // stdout now goes into the pipe
      dup(pipeFds[1]);
      close(pipeFds[0]);
      close(pipeFds[1]);
      exec(firstCommand[0], firstCommand);
      exit();
    }
    if(fork() == 0){
      close(0);              // stdin now comes from the pipe
      dup(pipeFds[0]);
      close(pipeFds[0]);
      close(pipeFds[1]);
      exec(secondCommand[0], secondCommand);
      exit();
    }
    close(pipeFds[0]);
    close(pipeFds[1]);
    wait();
    wait();
  }

  printf(STDOUT, "-> %d ticks\n", uptime() - startTick);
}

int
main(int argc, char *argv[])
{
  int childPids[NUM_CHILDREN];
  int childJobLengths[NUM_CHILDREN];
  int finishedPid, i;

  // 1. Calling process
  printf(STDOUT, "Self (pid %d): job length %d (range %d-%d)\n", getpid(), sjf_job_length(getpid()), MIN_JOB_LENGTH, MAX_JOB_LENGTH);

  // 2. Finished child
  finishedPid = fork();
  if(finishedPid == 0)
    exit();
  sleep(SETTLE_TICKS);
  printf(STDOUT, "Finished (pid %d): %d\n", finishedPid, sjf_job_length(finishedPid));
  wait();

  // 3. Process that does not exist.
  printf(STDOUT, "Nonexistent (pid %d): %d\n", NONEXISTENT_PID, sjf_job_length(NONEXISTENT_PID));

  // 4. Scheduling order
  for(i = 0; i < NUM_CHILDREN; i++){
    childPids[i] = fork();
    if(childPids[i] == 0){
      printf(STDOUT, "pid %d (length %d) started\n", getpid(), sjf_job_length(getpid()));
      burnTicks(CHILD_WORK_TICKS);
      printf(STDOUT, "pid %d finished\n", getpid());
      exit();
    }
    childJobLengths[i] = sjf_job_length(childPids[i]);
  }

  for(i = 0; i < NUM_CHILDREN; i++)
    wait();

  for(i = 0; i < NUM_CHILDREN; i++)
    printf(STDOUT, "Runnable child (pid %d): job length %d\n", childPids[i], childJobLengths[i]);

  // 5. Existing programs (sort -u stands in for uniq, grep for find)
  char *lsCommand[] = {"ls", 0};
  char *wcCommand[] = {"wc", 0};
  char *stressfsCommand[] = {"stressfs", 0};
  char *uniqueSortCommand[] = {"sort", "-u", "sortDups.txt", 0};
  char *grepCommand[] = {"grep", "-i", "building", "README", 0};
  char *forkTestCommand[] = {"forktest", 0};
  char *ticksRunningTestCommand[] = {"ticks_running_test", 0};
  char *catDupsCommand[] = {"cat", "sortDups.txt", 0};
  char *uniqueSortStdinCommand[] = {"sort", "-u", 0};
  char *catReadmeCommand[] = {"cat", "README", 0};
  char *grepStdinCommand[] = {"grep", "-i", "building", 0};

  runAndTime("ls | wc", lsCommand, wcCommand);
  runAndTime("stressfs", stressfsCommand, 0);
  runAndTime("sort -u sortDups.txt", uniqueSortCommand, 0);
  runAndTime("grep -i building README", grepCommand, 0);
  runAndTime("forktest", forkTestCommand, 0);
  runAndTime("ticks_running_test", ticksRunningTestCommand, 0);
  runAndTime("cat sortDups.txt | sort -u", catDupsCommand, uniqueSortStdinCommand);
  runAndTime("cat README | grep -i building", catReadmeCommand, grepStdinCommand);

  exit();
}
