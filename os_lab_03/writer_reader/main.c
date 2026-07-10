#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/stat.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/signal.h>
#include <errno.h>

#define WRITERS 3
#define READERS 5

#define ACTIVE_READERS  0
#define WRITE_QUEUE     1
#define READ_QUEUE      2
#define ACTIVE_WRITER   3
#define BIN_WRITER      4

#define P -1
#define V  1

struct sembuf start_read[] = {
  {READ_QUEUE, V, 0},
  {ACTIVE_WRITER, 0, 0},
  {WRITE_QUEUE, 0, 0},
  {ACTIVE_READERS, V, 0},
  {READ_QUEUE, P, 0},
};

struct sembuf stop_read[] = {
  {ACTIVE_READERS, P, 0},
};

struct sembuf start_write[] = {  
  {WRITE_QUEUE, V, 0},
  {ACTIVE_READERS, 0, 0},
  {BIN_WRITER, P, 0},
  {ACTIVE_WRITER, 0, 0},
  {ACTIVE_WRITER, V, 0},
  {WRITE_QUEUE, P, 0},
};

struct sembuf stop_write[] = {
  {ACTIVE_WRITER, P, 0},
  {BIN_WRITER, V, 0},
};

char *number;
int flag = 1;

void sig_catch(int sig_num) {
    flag = 0;
    printf("Signal %d caught by %d\n", sig_num, getpid());
}

int writer(int semid) {
  while(flag) {
    sleep(rand()%5);
    if (semop(semid, start_write, 6) == -1)
    {
      perror("semop");
      printf("PID - %d, Error - %d\n", getpid(), errno);
      exit(1);
    }

    *number = ++(*number) % 26;
    char ch = 'a' + (*number);
    printf("%d Writed: %c\n", getpid(), ch);

    if (semop(semid, stop_write, 2) == -1)
    {
      perror("semop");
      printf("PID - %d, Error - %d\n", getpid(), errno);
      exit(1);
    }
  }

  if (shmdt(number) == -1) {
    perror("shmdt");
    exit(1);
  }

  return 0;
}

int reader(int semid) {
  while(flag) {
    sleep(rand()%5);
    if (semop(semid, start_read, 5) == -1)
    {
      perror("semop");
      printf("PID - %d, Error - %d\n", getpid(), errno);
      exit(1);
    }
    char ch = 'a' + (*number);
    printf("%d Readed: %c\n", getpid(), ch);
    
    if (semop(semid, stop_read, 1) == -1)
    {
      perror("semop");
      printf("PID - %d, Error - %d\n", getpid(), errno);
      exit(1);
    }
  }

  if (shmdt(number) == -1) {
    perror("shmdt");
    exit(1);
  }

  return 0;
}

int main(void)  {
  signal(SIGINT, sig_catch);

  int perms = S_IRWXU | S_IRWXG | S_IRWXO;

  key_t semkey;
  key_t shmkey;
  int shmid;
  int semid;


  if ((semkey=ftok("./buffer", 1))==-1) {
        perror("ftok");
        exit(1);
  }
  if ((semid=semget(semkey, 4096, IPC_CREAT | perms))==-1) {
        perror("semget");
        exit(1);
  }
  if ((shmkey=ftok("./buffer", 2))==-1) {
        perror("ftok");
        exit(1);
  }
  if ((shmid=shmget(shmkey, 4096, IPC_CREAT | perms))==-1) {
        perror("shmget");
        exit(1);
  }
  number=(char*)shmat(shmid, NULL, 0);
  if (number==(char*)-1) {
        perror("shmat");
        exit(1);
  }
  *number = -1;

  if (semctl(semid, ACTIVE_READERS, SETVAL, 0) == -1) {
        perror("semctl");
        exit(1);
  }
  if (semctl(semid, WRITE_QUEUE, SETVAL, 0) == -1) {
      perror("semctl");
      exit(1);
  }
  if (semctl(semid, READ_QUEUE, SETVAL, 0) == -1) {
      perror("semctl");
      exit(1);
  }
  if (semctl(semid, ACTIVE_WRITER, SETVAL, 0) == -1) {
      perror("semctl");
      exit(1);
  }
  if (semctl(semid, BIN_WRITER, SETVAL, 1) == -1) {
      perror("semctl");
      exit(1);
  }

  pid_t childpid;
  for (int i = 0; i < WRITERS; i++) {
    if ((childpid=fork())==-1) {
      perror("Can't fork.\n");
      exit(1);
    }
    else if (childpid == 0) {
      writer(semid);
      exit(0);
    }
  }

  for (int i = 0; i < READERS; i++) {
    if ((childpid=fork())==-1) {
      perror("Can't fork.\n");
      exit(1);
    }
    else if (childpid == 0) {
      reader(semid);
      exit(0);
    } 
  }

  for (int i = 0; i < READERS + WRITERS; i++) {
        int status;
        pid_t wPid = wait(&status);
        if (wPid == -1)
        {
            perror("wait error");
            exit(1); 
        }

        if (WIFEXITED(status)) {
            printf("%d exited, status=%d\n", wPid, WEXITSTATUS(status));}
        else if (WIFSIGNALED(status)) {
            printf("%d killed by signal %d\n", wPid, WTERMSIG(status));}
        else if (WIFSTOPPED(status)) {
            printf("%d stopped by signal %d\n", wPid, WSTOPSIG(status));}
    }

  if (shmctl(semid, IPC_RMID, 0) == -1) {
    perror("shmctl");
    exit(1);
  }
  if (semctl(shmid, 0, IPC_RMID) == -1) {
      perror("semctl");
      exit(1);
  }

  return 0;
}