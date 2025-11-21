#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include "../include/command.h"
#include "../include/builtin.h"

// ======================= requirement 2.3 =======================
/**
 * @brief 
 * Redirect command's stdin and stdout to the specified file descriptor
 * If you want to implement ( < , > ), use "in_file" and "out_file" included the cmd_node structure
 * If you want to implement ( | ), use "in" and "out" included the cmd_node structure.
 *
 * @param p cmd_node structure
 * 
 */
void redirection(struct cmd_node *p){
	if(p->in_file) {	// <
		int fd = open(p->in_file, O_RDONLY);
		if(fd == -1) {
			perror("Open file");
            exit(EXIT_FAILURE);
		}
		dup2(fd, 0);	// redirect stdin to fd
		close(fd);
	}
	else if(p->in != 0){	// pipe process A (redirect fd[3] input)
		dup2(p->in, 0);
	}

	if(p->out_file) {	// >
		int fd = open(p->out_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
		if(fd == -1) {
			perror("Open file");
            exit(EXIT_FAILURE);
		}
		dup2(fd, 1);	// redirect stdout to fd
		close(fd);
	}
	else if(p->out != 1){	// pipe process B (redirect fd[4] output)
		dup2(p->out, 1);
	}
}
// ===============================================================

// ======================= requirement 2.2 =======================
/**
 * @brief 
 * Execute external command
 * The external command is mainly divided into the following two steps:
 * 1. Call "fork()" to create child process
 * 2. Call "execvp()" to execute the corresponding executable file
 * @param p cmd_node structure
 * @return int 
 * Return execution status
 */
int spawn_proc(struct cmd_node *p)
{
	pid_t pid = fork();

	if(pid < 0) {
		perror("fork");
		exit(EXIT_FAILURE);
	}
	else if(pid == 0) {		// child
		redirection(p);

		int status = execvp(p->args[0], p->args);
		if(status == -1) {
			perror("execvp");
            exit(EXIT_FAILURE);
		}
	}
	else {	// parent
		int wstatus;
		waitpid(pid, &wstatus, 0);
		if(!WIFEXITED(wstatus)) {
			perror("Child process error");
		}
	}
	
	return 1;
}
// ===============================================================


// ======================= requirement 2.4 =======================
/**
 * @brief 
 * Use "pipe()" to create a communication bridge between processes
 * Call "spawn_proc()" in order according to the number of cmd_node
 * @param cmd Command structure  
 * @return int
 * Return execution status 
 */
int fork_cmd_node(struct cmd *cmd)
{
	int in_fd = 0;	// prev node pipe read
	struct cmd_node *p = cmd->head;
	while (p) {
		int fd[2];
		p->in = in_fd;

		if(p->next) {
			if(pipe(fd) == -1) {
				perror("pipe");
				exit(EXIT_FAILURE);
			}

			p->out = fd[1];	 // curr node output is to pipe
			p->next->in = fd[0];	// next node input is from pipe read
		}
		else {
			p->out = 1;	// last node output is stdout
		}
		spawn_proc(p);

		if(p->in != 0) close(p->in);
		if(p->out != 1) close(p->out);

		if(p->next) in_fd = fd[0];
		p = p->next;
	}
	
	return 1;
}
// ===============================================================


void shell()
{
	while (1) {
		printf(">>> $ ");
		char *buffer = read_line();
		if (buffer == NULL)
			continue;

		struct cmd *cmd = split_line(buffer);
		
		int status = -1;
		// only a single command
		struct cmd_node *temp = cmd->head;
		
		if(temp->next == NULL){
			status = searchBuiltInCommand(temp);
			if (status != -1){
				int in = dup(STDIN_FILENO), out = dup(STDOUT_FILENO);
				if( in == -1 | out == -1)
					perror("dup");
				redirection(temp);
				status = execBuiltInCommand(status,temp);

				// recover shell stdin and stdout
				if (temp->in_file)  dup2(in, 0);
				if (temp->out_file){
					dup2(out, 1);
				}
				close(in);
				close(out);
			}
			else{
				//external command
				status = spawn_proc(cmd->head);
			}
		}
		// There are multiple commands ( | )
		else{
			status = fork_cmd_node(cmd);
		}
		// free space
		while (cmd->head) {
			
			struct cmd_node *temp = cmd->head;
      		cmd->head = cmd->head->next;
			free(temp->args);
   	    	free(temp);
   		}
		free(cmd);
		free(buffer);
		
		if (status == 0)
			break;
	}
}
