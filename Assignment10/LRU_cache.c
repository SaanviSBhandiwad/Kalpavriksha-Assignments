#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HASH_TABLE_SIZE 1009
#define MAX_DATA_LENGTH 101

struct QueueNode
{
    int key;
    char data[MAX_DATA_LENGTH];
    struct QueueNode *previousNode;
    struct QueueNode *nextNode;
};

struct HashEntry
{
    int key;
    struct QueueNode *queueNodePointer;
    struct HashEntry *nextEntry;
};

struct HashEntry *hashTable[HASH_TABLE_SIZE];
struct QueueNode *headNode = NULL;
struct QueueNode *tailNode = NULL;
int cacheCapacity = 0;
int currentCacheSize = 0;

// Converts a key into a bucket index of the hash table
int getHashIndex(int key)
{
    int index = key % HASH_TABLE_SIZE;

    if (index < 0)
    {
        index = index + HASH_TABLE_SIZE;
    }

    return index;
}

// Searches the hash map for a key and returns its queue node, or NULL if not found
struct QueueNode *findInHashMap(int key)
{
    int index = getHashIndex(key);
    struct HashEntry *currentEntry = hashTable[index];

    while (currentEntry != NULL)
    {
        if (currentEntry->key == key)
        {
            return currentEntry->queueNodePointer;
        }
        currentEntry = currentEntry->nextEntry;
    }

    return NULL;
}

// Adds a key and its queue node pointer into the hash map
void insertInHashMap(int key, struct QueueNode *queueNodePointer)
{
    int index = getHashIndex(key);
    struct HashEntry *newEntry = (struct HashEntry *)malloc(sizeof(struct HashEntry));

    newEntry->key = key;
    newEntry->queueNodePointer = queueNodePointer;
    newEntry->nextEntry = hashTable[index];
    hashTable[index] = newEntry;
}

// Removes a key from the hash map and frees its entry
void removeFromHashMap(int key)
{
    int index = getHashIndex(key);
    struct HashEntry *currentEntry = hashTable[index];
    struct HashEntry *previousEntry = NULL;

    while (currentEntry != NULL)
    {
        if (currentEntry->key == key)
        {
            if (previousEntry == NULL)
            {
                hashTable[index] = currentEntry->nextEntry;
            }
            else
            {
                previousEntry->nextEntry = currentEntry->nextEntry;
            }
            free(currentEntry);
            return;
        }
        previousEntry = currentEntry;
        currentEntry = currentEntry->nextEntry;
    }
}

// Places a node at the front (head) of the queue, which is the most recently used position
void addNodeToFront(struct QueueNode *nodeToAdd)
{
    nodeToAdd->previousNode = NULL;
    nodeToAdd->nextNode = headNode;

    if (headNode != NULL)
    {
        headNode->previousNode = nodeToAdd;
    }

    headNode = nodeToAdd;

    if (tailNode == NULL)
    {
        tailNode = nodeToAdd;
    }
}

// Unlinks a node from the queue without freeing it
void removeNodeFromQueue(struct QueueNode *nodeToRemove)
{
    if (nodeToRemove->previousNode != NULL)
    {
        nodeToRemove->previousNode->nextNode = nodeToRemove->nextNode;
    }
    else
    {
        headNode = nodeToRemove->nextNode;
    }

    if (nodeToRemove->nextNode != NULL)
    {
        nodeToRemove->nextNode->previousNode = nodeToRemove->previousNode;
    }
    else
    {
        tailNode = nodeToRemove->previousNode;
    }

    nodeToRemove->previousNode = NULL;
    nodeToRemove->nextNode = NULL;
}

// Removes the rear (tail) node, which is the least recently used item, from queue and hash map
void evictLeastRecentlyUsed()
{
    struct QueueNode *nodeToEvict = tailNode;

    if (nodeToEvict == NULL)
    {
        return;
    }

    removeFromHashMap(nodeToEvict->key);
    removeNodeFromQueue(nodeToEvict);
    free(nodeToEvict);
    currentCacheSize--;
}

// Initializes the cache with the given capacity
void createCache(int capacity)
{
    int index;

    cacheCapacity = capacity;
    currentCacheSize = 0;
    headNode = NULL;
    tailNode = NULL;

    for (index = 0; index < HASH_TABLE_SIZE; index++)
    {
        hashTable[index] = NULL;
    }
}

// Returns the data for a key and marks it most recently used, or NULL if the key is not found
char *get(int key)
{
    struct QueueNode *foundNode = findInHashMap(key);

    if (foundNode == NULL)
    {
        return NULL;
    }

    removeNodeFromQueue(foundNode);
    addNodeToFront(foundNode);

    return foundNode->data;
}

// Updates the data if the key exists, otherwise inserts it and evicts the LRU item if capacity is exceeded
void put(int key, char *data)
{
    struct QueueNode *existingNode = findInHashMap(key);
    struct QueueNode *newNode;

    if (existingNode != NULL)
    {
        strcpy(existingNode->data, data);
        removeNodeFromQueue(existingNode);
        addNodeToFront(existingNode);
        return;
    }

    newNode = (struct QueueNode *)malloc(sizeof(struct QueueNode));
    newNode->key = key;
    strcpy(newNode->data, data);

    addNodeToFront(newNode);
    insertInHashMap(key, newNode);
    currentCacheSize++;

    if (currentCacheSize > cacheCapacity)
    {
        evictLeastRecentlyUsed();
    }
}

// Reads commands from input and runs them until the exit command
int main()
{
    char commandName[20];
    char dataValue[MAX_DATA_LENGTH];
    int capacityValue;
    int keyValue;
    char *resultData;

    while (scanf("%19s", commandName) == 1)
    {
        if (strcmp(commandName, "exit") == 0)
        {
            break;
        }
        else if (strcmp(commandName, "createCache") == 0)
        {
            scanf("%d", &capacityValue);
            createCache(capacityValue);
        }
        else if (strcmp(commandName, "put") == 0)
        {
            scanf("%d %100s", &keyValue, dataValue);
            put(keyValue, dataValue);
        }
        else if (strcmp(commandName, "get") == 0)
        {
            scanf("%d", &keyValue);
            resultData = get(keyValue);

            if (resultData == NULL)
            {
                printf("NULL\n");
            }
            else
            {
                printf("%s\n", resultData);
            }
        }
    }

    return 0;
}