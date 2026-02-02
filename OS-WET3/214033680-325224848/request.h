#ifndef __REQUEST_H__
#define __REQUEST_H__

#include <sys/time.h>
#include "Queue.h"
struct Queue;
typedef struct Queue Queue;

Queue waiting_queue;
Queue working_queue;
Queue vip_waiting_queue;

typedef struct Threads_stats{
	int id;
	int stat_req;
	int dynm_req;
	int total_req;
} * threads_stats;

// handle a request
void requestHandle(int fd, struct timeval arrival, struct timeval dispatch, threads_stats t_stats);

//  Returns True/False if realtime event
int getRequestMetaData(int fd);

typedef struct Request_stats
{
	int fd;
	struct timeval dispatch;
    struct timeval arrival;
    threads_stats thread_statistics;
} *request_stats;



#endif
