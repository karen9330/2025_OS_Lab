#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>  /* For O_* constants */
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/shm.h>
#include <semaphore.h>
#include <time.h>

#define MSG_PASSING 1   
#define SHARED_MEM 2
#define MSG_SIZE 1024

typedef struct {
    int flag;      // 1 for message passing, 2 for shared memory
    union{
        mqd_t mqd; //for system V api. You can replace it with structure for POSIX api
        char* shm_addr;
    }storage;
    sem_t *sem_sender, *sem_receiver;
} mailbox_t;


typedef struct {
    char msgText[1024];
} message_t;

void send(message_t message, mailbox_t* mailbox_ptr);