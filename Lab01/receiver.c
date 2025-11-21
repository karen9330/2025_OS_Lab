#include "receiver.h"

void receive(message_t* message_ptr, mailbox_t* mailbox_ptr){
    /*  TODO: 
        1. Use flag to determine the communication method
        2. According to the communication method, receive the message
    */
    
    if(mailbox_ptr->flag  == MSG_PASSING) {
        mq_receive(mailbox_ptr->storage.mqd, message_ptr->msgText, MSG_SIZE, NULL);
    }
    else {
        strcpy(message_ptr->msgText, (char*)mailbox_ptr->storage.shm_addr);
    }
    
}

int main(int argc, char* argv[]){
    /*  TODO: 
        1) Call receive(&message, &mailbox) according to the flow in slide 4
        2) Measure the total receiving time
        3) Get the mechanism from command line arguments
            • e.g. ./receiver 1
        4) Print information on the console according to the output format
        5) If the exit message is received, print the total receiving time and terminate the receiver.c
    */
    int mode = atoi(argv[1]);
    
    mailbox_t mailbox;
    mailbox.flag = mode;

    if(mailbox.flag == MSG_PASSING) {
        printf(BLUE "Message Passing\n" RESET);
        mailbox.storage.mqd = mq_open ("/MSG_PASSING_POSIX", O_RDONLY);    // open the existing message queue
    }
    else{
        printf(BLUE "Shared Memory\n" RESET);
        int shm_fd = shm_open("/SHM_POSIX", O_RDONLY, 0666);
        mailbox.storage.shm_addr = mmap(0, MSG_SIZE, PROT_READ, MAP_SHARED, shm_fd, 0);
    }

    mailbox.sem_sender = sem_open("/SEM_SENDER", 0);
    mailbox.sem_receiver = sem_open("/SEM_RECEIVER", 0);
    
    double time_taken = 0;
    struct timespec start, end;
    message_t message;
    while(1) {
    
        sem_wait(mailbox.sem_receiver);
        clock_gettime(CLOCK_MONOTONIC, &start);
        receive(&message, &mailbox);
        clock_gettime(CLOCK_MONOTONIC, &end);
        sem_post(mailbox.sem_sender);
        
        time_taken += (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) * 1e-9;
        if(strcmp(message.msgText, "EXIT") == 0) break;
        printf(BLUE "Receiving message: " RESET);
        printf("%s", message.msgText);
    }
    
    printf(RED "\nSender exit!\n" RESET);
    printf("Total time taken in receiving msg: %f s\n", time_taken);
    
    if(mailbox.flag == MSG_PASSING) {
        mq_close(mailbox.storage.mqd);
        mq_unlink("/MSG_PASSING_POSIX");
    }
    else {
        munmap(mailbox.storage.shm_addr, MSG_SIZE);
        shm_unlink("/SHM_POSIX");
    }

    sem_close(mailbox.sem_sender);
    sem_close(mailbox.sem_receiver);
    sem_unlink("/SEM_SENDER");
    sem_unlink("/SEM_RECEIVER");
    return 0;
}