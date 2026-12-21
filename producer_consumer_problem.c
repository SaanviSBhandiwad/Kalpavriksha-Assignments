#define remove stdioRemove
#include <stdio.h>
#undef remove
#include <stdlib.h>
#include <pthread.h>

#define MAX_THREADS 10
#define MAX_ELEMENTS 100000
#define MAX_CAPACITY 1000

struct ThreadData
{
    int startIndex;
    int numberOfElements;
};

int *buffer;
int bufferCapacity;
int front;
int rear;
int count;

int *inputValues;
int totalConsumed = 0;
long long totalSum = 0;

pthread_mutex_t mutex;
pthread_cond_t not_full;
pthread_cond_t not_empty;

// Creates the circular buffer, mutex and condition variables
void initializeBuffer(int capacity)
{
    buffer = (int *)malloc(capacity * sizeof(int));
    if (buffer == NULL)
    {
        printf("Memory allocation failed\n");
        exit(1);
    }

    bufferCapacity = capacity;
    front = 0;
    rear = 0;
    count = 0;

    pthread_mutex_init(&mutex, NULL);
    pthread_cond_init(&not_full, NULL);
    pthread_cond_init(&not_empty, NULL);
}

// Adds a value to the buffer, waits if the buffer is full
void insert(int value)
{
    pthread_mutex_lock(&mutex);

    while (count == bufferCapacity)
    {
        pthread_cond_wait(&not_full, &mutex);
    }

    buffer[rear] = value;
    rear = (rear + 1) % bufferCapacity;
    count++;

    pthread_cond_signal(&not_empty);
    pthread_mutex_unlock(&mutex);
}

// Takes a value out of the buffer, waits if the buffer is empty
static int remove(void)
{
    int value;

    pthread_mutex_lock(&mutex);

    while (count == 0)
    {
        pthread_cond_wait(&not_empty, &mutex);
    }

    value = buffer[front];
    front = (front + 1) % bufferCapacity;
    count--;

    pthread_cond_signal(&not_full);
    pthread_mutex_unlock(&mutex);

    return value;
}

// Producer thread inserts its own portion of the input values
void *produce(void *arg)
{
    struct ThreadData *data = (struct ThreadData *)arg;
    int i;

    for (i = data->startIndex; i < data->startIndex + data->numberOfElements; i++)
    {
        insert(inputValues[i]);
    }

    return NULL;
}

// Consumer thread removes its share of values and updates the count and sum
void *consume(void *arg)
{
    struct ThreadData *data = (struct ThreadData *)arg;
    int i;
    int value;

    for (i = 0; i < data->numberOfElements; i++)
    {
        value = remove();

        pthread_mutex_lock(&mutex);
        totalConsumed++;
        totalSum = totalSum + value;
        pthread_mutex_unlock(&mutex);
    }

    return NULL;
}

// Destroys the mutex and condition variables and frees the buffer
void destroyBuffer(void)
{
    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&not_full);
    pthread_cond_destroy(&not_empty);
    free(buffer);
}

// Divides the total elements equally among the threads
void divideWork(struct ThreadData data[], int numberOfThreads, int totalElements)
{
    int i;
    int startIndex = 0;

    for (i = 0; i < numberOfThreads; i++)
    {
        data[i].startIndex = startIndex;
        data[i].numberOfElements = totalElements / numberOfThreads;

        if (i < totalElements % numberOfThreads)
        {
            data[i].numberOfElements++;
        }

        startIndex = startIndex + data[i].numberOfElements;
    }
}

// Reads the input, runs all the threads and prints the result
int main(void)
{
    int totalElements;
    int producerCount;
    int consumerCount;
    int capacity;
    int i;

    pthread_t producers[MAX_THREADS];
    pthread_t consumers[MAX_THREADS];
    struct ThreadData producerData[MAX_THREADS];
    struct ThreadData consumerData[MAX_THREADS];

    if (scanf("%d %d %d %d", &totalElements, &producerCount, &consumerCount, &capacity) != 4)
    {
        printf("Invalid input\n");
        return 1;
    }

    if (totalElements < 1 || totalElements > MAX_ELEMENTS)
    {
        printf("Invalid number of elements\n");
        return 1;
    }

    if (producerCount < 1 || producerCount > MAX_THREADS)
    {
        printf("Invalid number of producers\n");
        return 1;
    }

    if (consumerCount < 1 || consumerCount > MAX_THREADS)
    {
        printf("Invalid number of consumers\n");
        return 1;
    }

    if (capacity < 1 || capacity > MAX_CAPACITY)
    {
        printf("Invalid buffer capacity\n");
        return 1;
    }

    inputValues = (int *)malloc(totalElements * sizeof(int));
    if (inputValues == NULL)
    {
        printf("Memory allocation failed\n");
        return 1;
    }

    for (i = 0; i < totalElements; i++)
    {
        if (scanf("%d", &inputValues[i]) != 1 || inputValues[i] <= 0)
        {
            printf("All elements must be positive integers\n");
            free(inputValues);
            return 1;
        }
    }

    initializeBuffer(capacity);
    divideWork(producerData, producerCount, totalElements);
    divideWork(consumerData, consumerCount, totalElements);

    for (i = 0; i < producerCount; i++)
    {
        if (pthread_create(&producers[i], NULL, produce, &producerData[i]) != 0)
        {
            printf("Could not create producer thread\n");
            exit(1);
        }
    }

    for (i = 0; i < consumerCount; i++)
    {
        if (pthread_create(&consumers[i], NULL, consume, &consumerData[i]) != 0)
        {
            printf("Could not create consumer thread\n");
            exit(1);
        }
    }

    for (i = 0; i < producerCount; i++)
    {
        pthread_join(producers[i], NULL);
    }

    for (i = 0; i < consumerCount; i++)
    {
        pthread_join(consumers[i], NULL);
    }

    printf("Total elements consumed: %d\n", totalConsumed);
    printf("Sum of elements: %lld\n", totalSum);

    destroyBuffer();
    free(inputValues);

    return 0;
}
