#include <windows.h>
#include <cstdio>
#include <ctime>
#include <unistd.h>
#include <process.h>
#include <signal.h>

#define READERS 5
#define WRITERS 3

static HANDLE canRead;
static HANDLE canWrite;
static HANDLE mutex;

static LONG waitingWriters = 0;
static LONG waitingReaders = 0;
static LONG activeReaders = 0;
static BOOL activeWriting = false;

static CHAR value = ' ';
static BOOL flag = true;

void StartRead() {
    InterlockedIncrement(&waitingReaders);

    if (activeWriting || WaitForSingleObject(canWrite, 0) == WAIT_OBJECT_0)
        WaitForSingleObject(canRead, INFINITE);

    InterlockedDecrement(&waitingReaders);
    InterlockedIncrement(&activeReaders);
    SetEvent(canRead);
}

void StopRead() {
    InterlockedDecrement(&activeReaders);
    if (!activeReaders)
        SetEvent(canWrite);
}

void StartWrite() {
    InterlockedIncrement(&waitingWriters);

    if (activeWriting || WaitForSingleObject(canRead, 0) == WAIT_OBJECT_0)
        WaitForSingleObject(canWrite, INFINITE);

    WaitForSingleObject(mutex, INFINITE);
    InterlockedDecrement(&waitingWriters);
//    activeWriting = true;
    ReleaseMutex(mutex);
}

void StopWrite() {
    ResetEvent(canWrite);
//    activeWriting = false;

    if (waitingReaders)
        SetEvent(canRead);
    else
        SetEvent(canWrite);
}

DWORD reader(PVOID param) {
    srand(*(int*)param);
    while (flag)
    {
        sleep(rand() % 3);
        StartRead();
        printf("%d Read: %c\n", *(int*)param, value);
        StopRead();
    }
    ExitThread(0);
}

DWORD writer(PVOID param) {
    srand(*(int*)param);
    while (flag)
    {
        sleep(rand() % 3);
        StartWrite();
        if (value == ' ') value = 'a' - 1;
        if (value != 'z') ++value;
        else value = 'a';
        printf("%d Wrote: %c\n", *(int*)param, value);
        StopWrite();
    }
    ExitThread(0);
}

void handler(int signum) {
    flag = false;
    printf("signal %d caught\n", signum);
}

INT main() {
    signal(SIGINT, handler);
    HANDLE pthreads[READERS + WRITERS];

    if ((mutex = CreateMutex(NULL, FALSE, NULL)) == NULL) {
        perror("CreateMutex");
        exit(1);
    }

    if ((canRead = CreateEvent(NULL, FALSE, FALSE, NULL)) == NULL) {
        perror("CreateEvent");
        exit(1);
    }

    if ((canWrite = CreateEvent(NULL, TRUE, FALSE, NULL)) == NULL) {
        perror("CreateEvent");
        exit(1);
    }

    INT ids[READERS + WRITERS];
    DWORD dwThreadID;
    for (INT i = 0; i < WRITERS; i++) {
        ids[i] = i;
        if ((pthreads[i] = CreateThread(NULL, 0, reader, ids+i, 0, &dwThreadID)) == NULL)
        {
            perror("CreateThread");
            exit(1);
        }
    }

    for (INT i = WRITERS; i < WRITERS + READERS; i++) {
        ids[i] = i;
        if ((pthreads[i] = CreateThread(NULL, 0, writer, ids+i, 0, &dwThreadID)) == NULL)
        {
            perror("CreateThread");
            exit(1);
        }
    }

    for (INT i = 0; i < WRITERS + READERS; i++) {
        DWORD dw = WaitForSingleObject(pthreads[i], INFINITE);
        switch (dw)
        {
        case WAIT_OBJECT_0:
            printf("thread %d finished\n", ids[i]);
            break;
        case WAIT_TIMEOUT:
            printf("wait timeout %d\n", dw);
            break;
        case WAIT_FAILED:
            printf("wait failed %d\n", dw);
            break;
        }
    }

    for (INT i = 0; i < WRITERS + READERS; ++i)
        CloseHandle(pthreads[i]);
    CloseHandle(canRead);
    CloseHandle(canWrite);
    CloseHandle(mutex);

    return 0;
}
