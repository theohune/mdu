#ifndef QUEUE_H
#define QUEUE_H

#include <stdio.h>
#include <stdlib.h>

// Node structure for holding elements in the queue
typedef struct Node {
    void *element;
    struct Node *link;
} Node;

// Queue structure with front and rear pointers
typedef struct Queue {
    Node *front;
    Node *rear;
} Queue;

int isQueueEmpty(Queue *queue);
void enqueue(Queue *queue, void *data);
void *dequeue(Queue *queue);
void freeQueue(Queue *queue);
void *peek(Queue *queue);
void *peekLast(Queue *queue);
Queue *createQueue(void);

#endif 
