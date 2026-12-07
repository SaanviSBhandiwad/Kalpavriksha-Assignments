#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define TABLE_SIZE 11
#define NAME_LENGTH 50
#define LINE_LENGTH 200
#define MAX_KILL_EVENTS 100

typedef enum
{
    READY,
    RUNNING,
    WAITING,
    TERMINATED,
    KILLED
} ProcessState;

typedef struct PCB
{
    char name[NAME_LENGTH];
    int pid;
    int burstTime;
    int ioStartTime;
    int ioDuration;
    int cpuTimeDone;
    int ioTimeRemaining;
    int ioTimeSpent;
    int completionTime;
    ProcessState state;
    struct PCB *next;
} PCB;

typedef struct
{
    PCB *buckets[TABLE_SIZE];
} HashMap;

typedef struct QueueNode
{
    int pid;
    struct QueueNode *next;
} QueueNode;

typedef struct
{
    QueueNode *front;
    QueueNode *rear;
} Queue;

typedef struct
{
    int pid;
    int killTime;
} KillEvent;

HashMap pcbTable;
Queue readyQueue;
Queue waitingQueue;
Queue terminatedQueue;
KillEvent killEvents[MAX_KILL_EVENTS];
int killEventCount = 0;
int totalProcesses = 0;
int finishedProcesses = 0;

// Finds which bucket of the hashmap a pid belongs to 
int getHashIndex(int pid)
{
    return pid % TABLE_SIZE;
}

// Sets all hashmap buckets to empty
void initHashMap()
{
    int index;

    for (index = 0; index < TABLE_SIZE; index++)
    {
        pcbTable.buckets[index] = NULL;
    }
}

// Adds a PCB into the hashmap using its pid as key 
void insertPCB(PCB *process)
{
    int index = getHashIndex(process->pid);

    process->next = pcbTable.buckets[index];
    pcbTable.buckets[index] = process;
}

// Returns the PCB of the given pid, or NULL if it does not exist
PCB *findPCB(int pid)
{
    PCB *current = pcbTable.buckets[getHashIndex(pid)];

    while (current != NULL)
    {
        if (current->pid == pid)
        {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

// Frees every PCB stored in the hashmap
void freeHashMap()
{
    int index;
    PCB *current;
    PCB *nextProcess;

    for (index = 0; index < TABLE_SIZE; index++)
    {
        current = pcbTable.buckets[index];
        while (current != NULL)
        {
            nextProcess = current->next;
            free(current);
            current = nextProcess;
        }
        pcbTable.buckets[index] = NULL;
    }
}

// Makes a queue empty
void initQueue(Queue *queue)
{
    queue->front = NULL;
    queue->rear = NULL;
}

// Returns 1 if the queue has no processes, otherwise 0
int isQueueEmpty(Queue *queue)
{
    return queue->front == NULL;
}

// Adds a pid at the end of the queue
void enqueue(Queue *queue, int pid)
{
    QueueNode *newNode = (QueueNode *)malloc(sizeof(QueueNode));

    newNode->pid = pid;
    newNode->next = NULL;
    if (queue->rear == NULL)
    {
        queue->front = newNode;
        queue->rear = newNode;
    }
    else
    {
        queue->rear->next = newNode;
        queue->rear = newNode;
    }
}

// Removes and returns the pid at the front of the queue, returns -1 if empty
int dequeue(Queue *queue)
{
    QueueNode *frontNode;
    int pid;

    if (queue->front == NULL)
    {
        return -1;
    }
    frontNode = queue->front;
    pid = frontNode->pid;
    queue->front = frontNode->next;
    if (queue->front == NULL)
    {
        queue->rear = NULL;
    }
    free(frontNode);
    return pid;
}

// Removes a pid from any position in the queue
void removeFromQueue(Queue *queue, int pid)
{
    QueueNode *current = queue->front;
    QueueNode *previous = NULL;

    while (current != NULL)
    {
        if (current->pid == pid)
        {
            if (previous == NULL)
            {
                queue->front = current->next;
            }
            else
            {
                previous->next = current->next;
            }
            if (current == queue->rear)
            {
                queue->rear = previous;
            }
            free(current);
            return;
        }
        previous = current;
        current = current->next;
    }
}

// Creates a PCB for a new process, stores it in the hashmap and puts it in the ready queue
void createProcess(char *name, int pid, int burstTime, int ioStartTime, int ioDuration)
{
    PCB *process = (PCB *)malloc(sizeof(PCB));

    strcpy(process->name, name);
    process->pid = pid;
    process->burstTime = burstTime;
    process->ioStartTime = ioStartTime;
    process->ioDuration = ioDuration;
    process->cpuTimeDone = 0;
    process->ioTimeRemaining = 0;
    process->ioTimeSpent = 0;
    process->completionTime = 0;
    process->state = READY;
    insertPCB(process);
    enqueue(&readyQueue, pid);
    totalProcesses++;
}

// Reads process lines and KILL lines from the user, stops at a blank line or end of input
void readInput()
{
    char line[LINE_LENGTH];
    char firstWord[NAME_LENGTH];
    char name[NAME_LENGTH];
    int pid;
    int burstTime;
    int ioStartTime;
    int ioDuration;
    int killTime;

    printf("Enter processes as: <name> <pid> <burst_time> <io_start_time> <io_duration>\n");
    printf("Enter kill events as: KILL <pid> <kill_time>\n");
    printf("Press Enter on a blank line to start the simulation\n");

    while (fgets(line, LINE_LENGTH, stdin) != NULL)
    {
        if (sscanf(line, "%49s", firstWord) != 1)
        {
            break;
        }

        if (strcmp(firstWord, "KILL") == 0)
        {
            if (sscanf(line, "%*s %d %d", &pid, &killTime) != 2 || killTime < 0)
            {
                printf("Invalid kill event, ignored\n");
            }
            else if (killEventCount >= MAX_KILL_EVENTS)
            {
                printf("Too many kill events, ignored\n");
            }
            else
            {
                killEvents[killEventCount].pid = pid;
                killEvents[killEventCount].killTime = killTime;
                killEventCount++;
            }
        }
        else
        {
            if (sscanf(line, "%49s %d %d %d %d", name, &pid, &burstTime, &ioStartTime, &ioDuration) != 5)
            {
                printf("Invalid process line, ignored\n");
            }
            else if (pid <= 0 || burstTime <= 0 || ioStartTime < 0 || ioDuration < 0)
            {
                printf("Invalid values for process %s, ignored\n", name);
            }
            else if (findPCB(pid) != NULL)
            {
                printf("PID %d already exists, ignored\n", pid);
            }
            else
            {
                createProcess(name, pid, burstTime, ioStartTime, ioDuration);
            }
        }
    }
}

// Applies every kill event scheduled for the start of the given tick
void applyKillEvents(int currentTime, PCB **runningProcess)
{
    int index;
    PCB *process;

    for (index = 0; index < killEventCount; index++)
    {
        if (killEvents[index].killTime != currentTime)
        {
            continue;
        }

        process = findPCB(killEvents[index].pid);
        if (process == NULL || process->state == TERMINATED || process->state == KILLED)
        {
            continue;
        }

        if (process->state == RUNNING)
        {
            *runningProcess = NULL;
        }
        else if (process->state == READY)
        {
            removeFromQueue(&readyQueue, process->pid);
        }
        else if (process->state == WAITING)
        {
            removeFromQueue(&waitingQueue, process->pid);
        }

        process->state = KILLED;
        process->completionTime = currentTime;
        enqueue(&terminatedQueue, process->pid);
        finishedProcesses++;
        printf("[Time %d] %s (PID %d) was killed\n", currentTime, process->name, process->pid);
    }
}

// Reduces I/O time of every process in the waiting queue by one tick and moves finished ones to the ready queue 
void updateWaitingQueue(int endTime)
{
    QueueNode *current = waitingQueue.front;
    QueueNode *nextNode;
    PCB *process;

    while (current != NULL)
    {
        nextNode = current->next;
        process = findPCB(current->pid);
        process->ioTimeRemaining--;
        process->ioTimeSpent++;

        if (process->ioTimeRemaining == 0)
        {
            removeFromQueue(&waitingQueue, process->pid);
            process->state = READY;
            enqueue(&readyQueue, process->pid);
            printf("[Time %d] %s (PID %d) finished I/O and moved to ready queue\n", endTime, process->name, process->pid);
        }
        current = nextNode;
    }
}

// After a CPU tick, terminates the running process if it is done or sends it to the waiting queue if its I/O starts
void checkRunningProcess(PCB **runningProcess, int endTime)
{
    PCB *process = *runningProcess;

    if (process->cpuTimeDone >= process->burstTime)
    {
        process->state = TERMINATED;
        process->completionTime = endTime;
        enqueue(&terminatedQueue, process->pid);
        finishedProcesses++;
        *runningProcess = NULL;
        printf("[Time %d] %s (PID %d) completed execution\n", endTime, process->name, process->pid);
    }
    else if (process->ioDuration > 0 && process->cpuTimeDone == process->ioStartTime)
    {
        process->state = WAITING;
        process->ioTimeRemaining = process->ioDuration;
        enqueue(&waitingQueue, process->pid);
        *runningProcess = NULL;
        printf("[Time %d] %s (PID %d) moved to waiting queue for I/O\n", endTime, process->name, process->pid);
    }
}

//Runs the FCFS simulation tick by tick until every process is terminated or killed
void runScheduler()
{
    int currentTime = 0;
    int nextPid;
    PCB *runningProcess = NULL;

    printf("\n----- Execution Timeline -----\n");

    while (finishedProcesses < totalProcesses)
    {
        applyKillEvents(currentTime, &runningProcess);

        if (finishedProcesses == totalProcesses)
        {
            break;
        }

        if (runningProcess == NULL && !isQueueEmpty(&readyQueue))
        {
            nextPid = dequeue(&readyQueue);
            runningProcess = findPCB(nextPid);
            runningProcess->state = RUNNING;
        }

        sleep(1);

        if (runningProcess != NULL)
        {
            runningProcess->cpuTimeDone++;
            printf("Time %d-%d: %s (PID %d) running\n", currentTime, currentTime + 1, runningProcess->name, runningProcess->pid);
        }
        else
        {
            printf("Time %d-%d: CPU idle\n", currentTime, currentTime + 1);
        }

        updateWaitingQueue(currentTime + 1);

        if (runningProcess != NULL)
        {
            checkRunningProcess(&runningProcess, currentTime + 1);
        }

        currentTime++;
    }
}

// Removes every process from the terminated queue and prints its final details
void printResults()
{
    int pid;
    int turnaroundTime;
    int waitingTime;
    PCB *process;

    printf("\n----- Final Results -----\n");
    printf("%-6s %-15s %-12s %-10s %-12s %-10s %-12s\n", "PID", "Process Name", "Burst Time", "I/O Time", "Turnaround", "Waiting", "Status");

    while (!isQueueEmpty(&terminatedQueue))
    {
        pid = dequeue(&terminatedQueue);
        process = findPCB(pid);
        turnaroundTime = process->completionTime;
        waitingTime = turnaroundTime - process->cpuTimeDone - process->ioTimeSpent;

        printf("%-6d %-15s %-12d %-10d %-12d %-10d ", process->pid, process->name, process->burstTime, process->ioTimeSpent, turnaroundTime, waitingTime);
        if (process->state == KILLED)
        {
            printf("KILLED at %d\n", process->completionTime);
        }
        else
        {
            printf("OK\n");
        }
    }
}

int main()
{
    initHashMap();
    initQueue(&readyQueue);
    initQueue(&waitingQueue);
    initQueue(&terminatedQueue);

    readInput();

    if (totalProcesses == 0)
    {
        printf("No valid processes entered\n");
        return 0;
    }

    runScheduler();
    printResults();
    freeHashMap();
    return 0;
}