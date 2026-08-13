# 2025 Operating Systems Labs

This repository contains four labs from the Operating Systems course.  
The labs cover core operating-system concepts including inter-process communication, process management, multithreading, synchronization, Linux kernel modules, and file-system implementation.

## Overview

| Lab | Topic | Key Concepts |
| --- | --- | --- |
| Lab 1 | Inter-Process Communication | Message Queue, Shared Memory, Semaphore |
| Lab 2 | Unix Shell | `fork()`, `execvp()`, Pipe, I/O Redirection |
| Lab 3 | Multithreading & Linux Kernel Module | Spin Lock, Atomic Instruction, Pthreads, ProcFS |
| Lab 4 | Linux File System | VFS, inode, dentry, Data Block Allocation |

---

## Lab 1 — Inter-Process Communication

Implemented a sender-receiver communication system using two different IPC mechanisms:

- POSIX Message Queue
- POSIX Shared Memory

The sender reads messages from an input file and transfers them to the receiver. POSIX semaphores are used to synchronize the sender and receiver so that each message is processed in the correct order.

### Implementation

The same `send()` and `receive()` interface supports both communication mechanisms.

For **Message Passing**, the implementation uses:

- `mq_open()`
- `mq_send()`
- `mq_receive()`

For **Shared Memory**, the implementation uses:

- `shm_open()`
- `mmap()`
- `munmap()`

Two POSIX semaphores are used to coordinate sender and receiver execution. The communication time is measured separately so that the performance of message passing and shared memory can be compared.

### Usage

```bash
./receiver 1
./sender 1 input.txt
```

or

```bash
./receiver 2
./sender 2 input.txt
```

where:

```text
1 → Message Passing
2 → Shared Memory
```

---

## Lab 2 — Unix Shell

Implemented a simplified Unix shell in C.

The shell supports both built-in and external commands, together with input/output redirection and pipelines.

### Built-in Commands

The implemented shell supports:

- `help`
- `cd`
- `pwd`
- `echo`
- `exit`
- `record`

Built-in commands are executed directly by the shell process without creating a new process.

### External Commands

External commands are executed using:

1. `fork()` to create a child process.
2. `execvp()` to replace the child process with the requested program.
3. `waitpid()` to wait for the child process to terminate.

### I/O Redirection

Input and output redirection are implemented using file descriptors and `dup2()`.

```bash
cat < input.txt
cat test.txt > output.txt
```

### Pipeline

The shell also supports pipelines using `pipe()`.

```bash
cat test.txt | grep lab
```

---

## Lab 3 — Multithreading & Linux Kernel Module

This lab focuses on process synchronization, multithreaded computation, and communication between user space and kernel space.

### Part 1 — Spin Lock

Implemented synchronization mechanisms to protect critical sections shared by multiple threads.

Two approaches were implemented:

- POSIX `pthread_spin_lock`
- Custom spin lock using the atomic `xchg` instruction

### Part 2 — Multithreaded Matrix Multiplication

Implemented matrix multiplication using:

- Single-thread execution
- Two-thread execution

The workload is partitioned between two threads so that different parts of the output matrix can be calculated in parallel.

### Part 3 — Linux Kernel Module

Implemented a Linux kernel module that communicates with a userspace multithreaded program through the Linux Proc File System.

The module creates:

```text
/proc/mythread_info
```

and implements read/write operations for the proc file.

The kernel module obtains and displays process/thread information such as:

- Process ID
- Thread ID
- Priority
- Process state

Communication between user space and kernel space is performed using:

- `copy_to_user()`
- `copy_from_user()`

---

## Lab 4 — Linux File System

Implemented core operations of a custom Linux file system, `osfs`, as a Linux kernel module.

This lab explores how a file system interacts with the Linux Virtual File System (VFS) and how files and directories are represented internally.

### File-System Structures

The file system includes:

- Superblock
- Inode bitmap
- Data-block bitmap
- Inode table
- Data blocks

The main file-system abstractions include:

- `superblock` — stores global file-system metadata
- `inode` — stores metadata associated with a file or directory
- `dentry` — maps file names to inodes
- directory entry — records file names and corresponding inode numbers

### File Creation

Implemented `osfs_create()` for creating regular files through the VFS interface.

The implementation:

1. Retrieves the parent directory information.
2. Validates the file name.
3. Allocates and initializes a new VFS inode.
4. Initializes the corresponding `osfs_inode`.
5. Adds a directory entry to the parent directory.
6. Updates parent-directory metadata.
7. Associates the new inode with the VFS dentry.

### Directory Operations

Implemented:

- `osfs_lookup()`
- `osfs_iterate()`

These functions resolve file names to inodes and provide directory entries to the VFS layer.

### File Write

Implemented `osfs_write()` to transfer data from user space into the custom file system.

The write path:

1. Retrieves the inode and file-system information.
2. Allocates a data block if necessary.
3. Calculates the writable range.
4. Copies data from user space using `copy_from_user()`.
5. Updates file position and file size.
6. Updates inode metadata and timestamps.

### File Read

`osfs_read()` retrieves file contents from the corresponding data block and transfers them back to user space using `copy_to_user()`.

### Typical Workflow

```bash
make
sudo insmod osfs.ko

mkdir mnt
sudo mount -t osfs none mnt/

touch mnt/test
echo "Hello OSFS" > mnt/test
cat mnt/test
ls mnt
```

---

## Repository Structure

```text
2025_OS_Lab/
├── Lab01/
│   ├── sender.c
│   ├── sender.h
│   ├── receiver.c
│   ├── receiver.h
│   └── makefile
│
├── Lab02/
│   ├── include/
│   ├── src/
│   │   ├── builtin.c
│   │   ├── command.c
│   │   └── shell.c
│   └── makefile
│
├── Lab03/
│   ├── 1/
│   │   ├── 1_1/
│   │   └── 1_2/
│   ├── 2/
│   └── 3/
│
└── Lab04/
    ├── basic/
    └── bonus/
```
