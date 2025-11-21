#include "sender.h"

void send(message_t message, mailbox_t* mailbox_ptr){
    /*  TODO: 
        1. Use flag to determine the communication method
        2. According to the communication method, send the message
    */
    
    if(mailbox_ptr->flag == MSG_PASSING) {
        mq_send(mailbox_ptr->storage.mqd, message.msgText, MSG_SIZE, 0);
    }
    else {
        strcpy((char*)mailbox_ptr->storage.shm_addr, message.msgText);
    }
}

int main(int argc, char* argv[]){
    /*  TODO: 
        1) Call send(message, &mailbox) according to the flow in slide 4
        2) Measure the total sending time
        3) Get the mechanism and the input file from command line arguments
            • e.g. ./sender 1 input.txt
                    (1 for Message Passing, 2 for Shared Memory)
        4) Get the messages to be sent from the input file
        5) Print information on the console according to the output format
        6) If the message form the input file is EOF, send an exit message to the receiver.c
        7) Print the total sending time and terminate the sender.c
    */
    
    int mode = atoi(argv[1]);
    char *input_file = argv[2];
    
    mailbox_t mailbox;
    mailbox.flag = mode;

    if(mailbox.flag == MSG_PASSING) {
        printf(BLUE "Message Passing\n" RESET);
        struct mq_attr attr;
        attr.mq_flags = 0;    // blocking mode
        attr.mq_maxmsg = 10;  // queue size
        attr.mq_msgsize = MSG_SIZE;
        attr.mq_curmsgs = 0;
        // open the message queue
        // https://w3.cs.jmu.edu/kirkpams/OpenCSF/Books/csf/html/MQueues.html
        mailbox.storage.mqd= mq_open ("/MSG_PASSING_POSIX", O_CREAT | O_EXCL | O_WRONLY,  0600, &attr);
    }
    else{
        printf(BLUE "Shared Memory\n" RESET);
        int shm_fd = shm_open("/SHM_POSIX", O_CREAT | O_RDWR, 0666); 
        ftruncate(shm_fd, MSG_SIZE);
        mailbox.storage.shm_addr = mmap(0, MSG_SIZE, PROT_WRITE, MAP_SHARED, shm_fd, 0);
    }

    // create and initialize the semaphore
    // https://api.riot-os.org/group__posix__semaphore.html#ga852f6ee82ea5d50289e721f6dfb5af4f
    mailbox.sem_sender = sem_open("/SEM_SENDER", O_CREAT, 0666, 1);
    mailbox.sem_receiver = sem_open("/SEM_RECEIVER", O_CREAT, 0666, 0);
    
    double time_taken = 0;
    struct timespec start, end;
    
    message_t message;
    FILE *fptr = fopen(input_file, "r");
    while(fgets(message.msgText, MSG_SIZE, fptr)) {
        
        sem_wait(mailbox.sem_sender);
        clock_gettime(CLOCK_MONOTONIC, &start);
        send(message, &mailbox);
        clock_gettime(CLOCK_MONOTONIC, &end);
        sem_post(mailbox.sem_receiver);
        
        time_taken += (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) * 1e-9;
        printf(BLUE "Sending message: " RESET);
        printf("%s", message.msgText);
    }
    
    fclose(fptr);
    
    // sent EXIT to receiver
    strcpy(message.msgText, "EXIT");
    sem_wait(mailbox.sem_sender);   
    send(message, &mailbox);
    sem_post(mailbox.sem_receiver);

    printf(RED "\nEnd of input file! exit!\n" RESET);
    printf("Total time taken in sending msg: %f s\n", time_taken);
    
    if(mailbox.flag == MSG_PASSING) {
        mq_close(mailbox.storage.mqd);
    }
    else {
        munmap(mailbox.storage.shm_addr, MSG_SIZE);
    }
    
    sem_close(mailbox.sem_sender);
    sem_close(mailbox.sem_receiver);
    return 0;
}逐行解釋程式碼