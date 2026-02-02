//
// Created by nours on 13/01/2025.
//

#include "Queue.h"
#include <stdlib.h>
#include <pthread.h>


void Queue_init(Queue *queue){
    queue->first = NULL;
    queue->last = NULL;
    queue->size = 0;
    return;
}

void Queue_clear(Queue *queue)
{
    if (!queue)
    {
        return;
    }
    Queue_Node *delete_node = queue->first;
    while (delete_node)
    {
        Queue_Node *next_to_delete = delete_node->next;
        free(delete_node);
        delete_node = next_to_delete;
    }
    queue->size = 0;
    queue->first = NULL;
    queue->last = NULL;

    return;
}

void Queue_enqueue(Queue *queue, struct Request_stats *req){
      if (!queue){
        return;
      }
      Queue_Node *new_node =malloc(sizeof(Queue_Node));
        if (!new_node){
          return;
        }
       new_node->request_stats = req;
       new_node->next = NULL;
       new_node->prev = NULL;

      if(queue->size == 0){
        queue->first = new_node;
      }
      else{
        queue->last->next = new_node;
        new_node->prev = queue->last;
      }
      queue->size++;
      queue->last = new_node;

}

Queue_Node *remove_node(Queue *queue, Queue_Node *node)
{
    if (node->prev)
    {
        node->prev->next = node->next;
    }
    else
    {
        queue->first = node->next;
    }

    if (node->next)
    {
        node->next->prev = node->prev;
    }
    else
    {
        queue->last = node->prev;
    }

    queue->size--;
    return node;
}

struct Request_stats *Queue_dequeue(Queue *queue){

    if (queue == NULL)
    {
        return NULL;
    }
    if (queue->size == 0)
    {
        return NULL;
    }
    Queue_Node *node = remove_node(queue, queue->first);
    struct Request_stats* deleted = node->request_stats;
    free(node);
    return deleted;

}

void Queue_push_front(Queue *queue, struct Request_stats* req){

      if (!queue){
        return;
      }
      Queue_Node *new_node =malloc(sizeof(Queue_Node));
      if (!new_node){
        return;
      }
      new_node->request_stats = req;
      new_node->next = NULL;
      new_node->prev = NULL;

      if(queue->size == 0){
        queue->last = new_node;
      }
      else{
        queue->first->prev = new_node;
        new_node->next = queue->first;
      }
      queue->size++;
      queue->first = new_node;
}

void Queue_remove_by_item(Queue *queue, struct Request_stats* req){

  if (!queue){
    return;
  }

  Queue_Node *curr = queue->first;
  while (curr){
      if (req->fd == curr->request_stats->fd){
        free(remove_node(queue, curr));
        return;
      }
      curr = curr->next;
  }

}


struct Request_stats* Queue_remove_by_index(Queue *queue, int index)
{

    if (queue == NULL || index < 0 || index >= queue->size)
    {
        return NULL;
    }
    int counter = 0;
    Queue_Node *curr = queue->first;
    while (counter != index)
    {
        counter++;
        curr = curr->next;
    }
    Queue_Node* node = remove_node(queue, curr);
    struct Request_stats* removed = node->request_stats;
    free(node);
    return removed;
}
