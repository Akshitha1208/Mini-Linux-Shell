# Mini Linux Shell (C)

A custom Linux shell built in **C** to understand how Unix shells work internally.
This project demonstrates core **Operating System concepts** such as process creation,
inter-process communication, job control, and signal handling.



## Features

- Execute Linux commands with arguments
- Pipe support (`|`)
- Input (`<`) and output (`>`) redirection
- Background execution using `&`
- Foreground and background job control
  - `jobs` – list background jobs
  - `fg <pid>` – bring job to foreground
- Built-in commands:
  - `cd`
  - `exit`
- Signal handling (`Ctrl + C` stops command, not the shell)


## Concepts Demonstrated

- Process creation using `fork()`
- Program execution using `execvp()`
- Inter-process communication using pipes
- Job control and process synchronization
- File descriptor manipulation (`dup2`)
- Signal handling


## System Calls Used

`fork()`, `execvp()`, `waitpid()`, `pipe()`, `dup2()`, `open()`, `kill()`, `signal()`


## How to Compile and Run

### Requirements
- Linux / Ubuntu 
- GCC compiler 

(Tested on **Ubuntu via WSL**)

```bash
gcc mini_shell.c -o mini_shell
./mini_shell
