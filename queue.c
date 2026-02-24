#include "queue.h"


// Function to create an empty queue
Queue *createQueue(void) {
    Queue *q = (Queue *)malloc(sizeof(Queue));
    if (!q) {
        perror("Failed to allocate memory for queue");
        exit(EXIT_FAILURE);
    }
    q->front = q->rear = NULL;
    return q;
}

// Function to check if the queue is empty
int isQueueEmpty(Queue *q) {
    return (q->front == NULL);
}

// Function to enqueue an element into the queue
void enqueue(Queue *q, void *element) {
    Node *newNode = (Node *)malloc(sizeof(Node));
    if (!newNode) {
        perror("Failed to allocate memory for node");
        exit(EXIT_FAILURE);
    }
    newNode->element = element;
    newNode->link = NULL;
    
    if (isQueueEmpty(q)) {
        q->front = q->rear = newNode;
    } else {
        q->rear->link = newNode;
        q->rear = newNode;
    }
}

// Function to dequeue an element from the queue
void *dequeue(Queue *q) {
    if (isQueueEmpty(q)) {
        fprintf(stderr, "Queue is empty: dequeue\n");
        return NULL;
    }
    Node *temp = q->front;
    void *element = temp->element;
    q->front = temp->link;
    free(temp);
    return element;
}

// Function to peek at the front element of the queue without removing it
void *peek(Queue *q) {
    if (isQueueEmpty(q)) {
        fprintf(stderr, "Queue is empty: peek\n");
        return NULL;
    }
    return q->front->element;
}

// Function to peek at the rear element of the queue without removing it
void *peekLast(Queue *q) {
    if (isQueueEmpty(q)) {
        fprintf(stderr, "Queue is empty\n");
        return NULL;
    }
    return q->rear->element;
}

// Function to free the memory occupied by the queue and its elements
void freeQueue(Queue *q) {
    while (!isQueueEmpty(q)) {
        dequeue(q);
    }
    free(q);
}
