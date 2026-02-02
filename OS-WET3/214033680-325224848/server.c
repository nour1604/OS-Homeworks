#include "segel.h"
#include "request.h"
#include "Queue.h"


//
// server.c: A very, very simple web server
//
// To run:
//  ./server <portnum (above 2000)>
//
// Repeatedly handles HTTP requests sent to this port number.
// Most of the work is done within routines written in request.c
//

// HW3: Parse the new arguments too

//pthread_mutex_t lock;
//thread_cond_t worker_thread_cond;
//pthread_cond_t main_thread_cond;

pthread_cond_t worker_cond;
pthread_cond_t vip_thread_cond;
pthread_cond_t main_thread_cond;


int vip_working_size = 0;


int requests_size;
int num_threads;

void (*schedalg)(request_stats,int);


void block(request_stats request,int isVIP)
{
    //Wait till we get less requests..
    while (working_queue.size + waiting_queue.size
       + vip_waiting_queue.size + vip_working_size >= requests_size)
    {
       pthread_cond_wait(&main_thread_cond, &queue_lock);
    }if (isVIP) {
       Queue_enqueue(&vip_waiting_queue, request);
    }else {
       Queue_enqueue(&waiting_queue, request);
    }
}

//Drops the newest request if the queue is full.
void drop_tail(request_stats request,int isVIP)
{
    if(!isVIP) {
        Close(request->fd);
        free(request);
    }else{
        request_stats toDelete = Queue_remove_by_index(&waiting_queue,waiting_queue.size - 1);
        Close(toDelete->fd);
        free(toDelete);
        Queue_enqueue(&vip_waiting_queue,request);
    }

}

//Drops the oldest request to make room for the new one.
void drop_head(request_stats request,int isVIP)
{
    request_stats toDelete = Queue_dequeue(&waiting_queue);
    Close(toDelete->fd);
    free(toDelete);
    if(isVIP){
        Queue_enqueue(&vip_waiting_queue, request);
    }else{
        Queue_enqueue(&waiting_queue, request);
    }

}
// Waits until all requests in the queue are processed before handling new requests.
void block_flush(request_stats request,int isVIP)
{
    while (working_queue.size + waiting_queue.size + vip_waiting_queue.size
       + vip_working_size != 0)
    {
       pthread_cond_wait(&main_thread_cond, &queue_lock);
    }
    Close(request->fd); //closing the file d
    free(request); // freeing the request?!
}

//Randomly drops requests to make space.
void drop_random(request_stats request,int isVIP)
{
    int queue_size = waiting_queue.size;
    for (size_t i = 0; i < (queue_size + 1) / 2; i++)
    {
       request_stats remove = Queue_remove_by_index(&waiting_queue, rand() % waiting_queue.size);
       Close(remove->fd);
       free(remove);
    }
    if(isVIP){
        Queue_enqueue(&vip_waiting_queue, request);
    }else{
        Queue_enqueue(&waiting_queue, request);
    }
}

void getargs(int *port,int *threads_count, int *requests_size, void (**schedalg)(request_stats,int), int argc, char *argv[])
{
    if (argc != 5) {
       fprintf(stderr, "Usage: %s <port>\n", argv[0]);
       exit(1);
    }
    *port = atoi(argv[1]);
    *threads_count = atoi(argv[2]);
    if (*port <= 1024) {
       exit(1);
    }
    if (*threads_count <= 0)
    {
       exit(1);
    }
    *requests_size = atoi(argv[3]);
    if (*requests_size <= 0)
    {
       exit(1);
    }
    if (strcmp(argv[4], "block") == 0)
    {
       *schedalg = block;
    }
    else if (strcmp(argv[4], "dt") == 0)
    {
       *schedalg = drop_tail;
    }
    else if (strcmp(argv[4], "dh") == 0)
    {
       *schedalg = drop_head;
    }
    else if (strcmp(argv[4], "bf") == 0)
    {
       *schedalg = block_flush;
    }
    else if (strcmp(argv[4], "random") == 0)
    {
       *schedalg = drop_random;
    }
    else
    {
       exit(1);
    }

}
// Function to handle VIP requests
void *vip_thread_main(void *args) {
    struct Threads_stats t_stats;

  t_stats.id = ((int *)args)[0];
  t_stats.stat_req = 0;
  t_stats.dynm_req = 0;
  t_stats.total_req = 0;

    while (1) {

        pthread_mutex_lock(&queue_lock);

        while (vip_waiting_queue.size == 0) {
            pthread_cond_wait(&vip_thread_cond, &queue_lock);
        }

        request_stats request = Queue_dequeue(&vip_waiting_queue);
        request->thread_statistics = &t_stats;
        vip_working_size++;

        struct timeval tmp;
        gettimeofday(&tmp, NULL); // Capture the current time

        timersub(&tmp, &request->arrival, &request->dispatch);

        requestHandle(request->fd, request->arrival, request->dispatch,request->thread_statistics);
        Close(request->fd);
        vip_working_size--;
        pthread_cond_signal(&main_thread_cond);
        pthread_mutex_unlock(&queue_lock);
        free(request);
    }
    return NULL;
}


void *worker_thread_main(void *args) {

    struct Threads_stats t_stats;

    t_stats.id = ((int *)args)[0];
    t_stats.stat_req = 0;
    t_stats.dynm_req = 0;
    t_stats.total_req = 0;
    while (1)
    {
        pthread_mutex_lock(&queue_lock);

       while (waiting_queue.size == 0 || vip_waiting_queue.size + vip_working_size > 0)
       {
          pthread_cond_wait(&worker_cond, &queue_lock);
       }

        struct timeval tmp;
        request_stats request = Queue_dequeue(&waiting_queue);
        Queue_enqueue(&working_queue, request);
        gettimeofday(&tmp, NULL);
        timersub(&tmp, &request->arrival, &request->dispatch);

       request->thread_statistics = &t_stats;


       pthread_mutex_unlock(&queue_lock);


        requestHandle(request->fd, request->arrival, request->dispatch, request->thread_statistics);

        pthread_mutex_lock(&queue_lock);
        Queue_remove_by_item(&working_queue, request);
        Close(request->fd);
        pthread_cond_signal(&main_thread_cond);
        pthread_mutex_unlock(&queue_lock);
        free(request);
    }
    return NULL;
}
int main(int argc, char *argv[]) {
    int listenfd, port;
    struct sockaddr_in clientaddr;


    getargs(&port, &num_threads, &requests_size, &schedalg, argc, argv);

    Queue_init(&waiting_queue);
    Queue_init(&working_queue);
    Queue_init(&vip_waiting_queue);
   // Queue_init(&vip_working_queue);


    pthread_mutex_init(&queue_lock, NULL);
    pthread_cond_init(&worker_cond, NULL);
    pthread_cond_init(&vip_thread_cond, NULL);
    pthread_cond_init(&main_thread_cond, NULL);


    // Allocate threads
   //  pthread_t vip_thread;
    pthread_t *threads = malloc(sizeof(pthread_t) * num_threads);
    if (threads == NULL) {
        exit(1);
    }

    int *threads_arg = malloc(sizeof(int) * (num_threads + 1)); // Include space for VIP thread
    if (threads_arg == NULL) {
        free(threads);
        exit(1);
    }

    // Initialize worker threads
    for (int i = 0; i < num_threads; i++) {
        threads_arg[i] = i;
        if (pthread_create(&threads[i], NULL, worker_thread_main, &threads_arg[i]) != 0) {
            free(threads);
            free(threads_arg);
            exit(1);
        }
    }

    // Initialize VIP thread
    threads_arg[num_threads] = num_threads; // VIP thread ID
    if (pthread_create(&threads[num_threads], NULL, vip_thread_main, &threads_arg[num_threads]) != 0) {
        free(threads);
        free(threads_arg);
        exit(1);
    }

    listenfd = Open_listenfd(port);
    while (1) {
        request_stats request = (request_stats) malloc(
                sizeof(struct Request_stats)); //TODO
        int clientlen = sizeof(clientaddr);
        int connfd = Accept(listenfd, (SA *) &clientaddr,
                            (socklen_t * ) & clientlen);

        request->fd = connfd;
        gettimeofday(&(request->arrival), NULL);
        int totalSize = waiting_queue.size + working_queue.size +
                        vip_waiting_queue.size +
                        vip_working_size;


        pthread_mutex_lock(&queue_lock);
        int isVIP = getRequestMetaData(connfd);
        if (totalSize < requests_size) {
            if (isVIP) {
                Queue_enqueue(&vip_waiting_queue, request);
            } else {
                Queue_enqueue(&waiting_queue, request);
            }
        } else {
            if (waiting_queue.size == 0) {
                block(request, isVIP);
            } else {
                schedalg(request, isVIP);
            }
        }
        if(vip_waiting_queue.size > 0 || vip_working_size){
            pthread_cond_signal(&vip_thread_cond);
        }else {
            pthread_cond_signal(&worker_cond);
        }
        pthread_mutex_unlock(&queue_lock);
    }

    // Cleanup
    free(threads);
    free(threads_arg);
    return 0;
}