//
// Created by nours on 13/01/2025.
//

#ifndef QUEUE_H
#define QUEUE_H

#include <pthread.h>
#include "request.h"

pthread_mutex_t queue_lock;

typedef struct Queue_Node
{
    struct Request_stats *request_stats;
    struct Queue_Node *prev;
    struct Queue_Node *next;
} Queue_Node;

typedef struct Queue
{
    // the first item is the first in, the last item is the last in (FIFO)
    int size;
    struct Queue_Node *first; // points to the begging of the linked list (and the first item in)
    struct Queue_Node *last;  // points to the end of the linked list (and the last item in)
} Queue;


void Queue_init(Queue *q);

void Queue_clear(Queue *q);

void Queue_enqueue(Queue *q, struct Request_stats *item);

void Queue_push_front(Queue *q, struct Request_stats* item);

struct Request_stats *Queue_dequeue(Queue *q);

void Queue_remove_by_item(Queue *q, struct Request_stats *item);

struct Request_stats *Queue_remove_by_index(Queue *q, int index);




#endif //QUEUE_H
