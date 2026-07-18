# Linux Process Management

A Linux application written in C that demonstrates process creation and inter-process communication using POSIX system calls.

## Features

- Creates multiple child processes using `fork()`
- Parent-child communication with pipes
- Round-robin and random task assignment
- Event monitoring using `select()`
- Graceful process termination using signals
- Uses `waitpid()` to avoid zombie processes

## Technologies

- C
- Linux
- POSIX
- fork()
- pipe()
- select()
- signals
- waitpid()