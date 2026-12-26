MyShell Pro

A modular, educational Unix-like command interpreter written in C for Kali Linux and other Linux distributions.

About the Project

MyShell Pro is a lightweight Unix-like shell developed in C to demonstrate core operating system concepts, including process management, command execution, piping, input/output redirection, and filesystem operations.

The project provides an interactive command-line environment with support for built-in commands, external program execution, background processes, and a sandboxed virtual filesystem.

Features
Command Execution
Interactive command prompt.
Script-file execution mode.
External command execution using fork(), execvp(), and waitpid().
Quoted arguments and backslash escaping.
Process Management
Background process execution using &.
Basic job tracking with jobs.
Nonblocking background process reaping.
Process inspection through Linux /proc using psmini.
Process priority inspection and modification using priority.
Piping and Redirection
Command pipelines using |.
Input redirection using <.
Output redirection using >.
Append redirection using >>.
Built-in Commands
cd – Change the current working directory.
pwd – Display the current directory.
help – Display available commands.
history – View command history.
clear – Clear the terminal.
jobs – Display background jobs.
exit – Exit the shell.
File Utilities
mkdir
touch
cat
cp
mv
rm
chmod
Virtual Filesystem

MyShell Pro includes a sandboxed, project-local mini filesystem with the following commands:

vls – List virtual files.
vcreate – Create a virtual file.
vwrite – Write data to a virtual file.
vread – Read virtual file contents.
vdelete – Delete a virtual file.
vinfo – Display virtual filesystem information.

Virtual filesystem data is stored in the virtual_fs/ directory.

Technologies Used
Programming Language: C
Operating System: Linux
System Calls: fork(), execvp(), waitpid()
Linux Interfaces: /proc
Build System: GNU Make
Testing Tools: Valgrind
Installation and Setup
Prerequisites

Make sure you have the following installed:

Kali Linux or another Linux distribution.
GCC compiler.
GNU Make.
Valgrind (optional, for memory testing).
Step 1: Install Dependencies
bash
sudo apt update
sudo apt install build-essential

Step 2: Clone the Repository
bash
git clone YOUR_REPOSITORY_URL

Step 3: Navigate to the Project Directory
bash
cd MyShell-Pro

Step 4: Build the Project
bash
make

Step 5: Run MyShell Pro
bash
./myshell

Running Scripts

MyShell Pro supports script-file execution.

Run an existing example:

bash
./myshell examples/demo.ms


You can also create your own .ms script files and execute them using the same approach.

Usage Examples

Below are examples of commands supported by MyShell Pro:

bash
# Display current directory
pwd

# Execute external commands
echo "hello world"

# Execute commands through a pipeline
cat README.md | grep Features

# Redirect output to a file
echo hello > output.txt

# Append output to an existing file
echo another >> output.txt

# Run a process in the background
sleep 10 &

# Display background jobs
jobs

# Inspect running processes
psmini

# Create a virtual file
vcreate notes.txt

# Write to a virtual file
vwrite notes.txt first note

# Read virtual file contents
vread notes.txt

Testing and Validation

Run the automated test suite:

bash
make test


Perform memory and leak checks using Valgrind:

bash
valgrind --leak-check=full ./myshell


The automated tests currently cover:

Shell startup.
External command execution.
Pipeline execution.
Output redirection.

Additional manual testing is recommended for the remaining features.

Limitations

MyShell Pro is an educational shell and is not intended to replace Bash or other production-grade shells.

The current implementation does not support:

Variable expansion.
Command substitution.
Filename globbing.
Full POSIX quoting rules.
Shell scripting control flow.
Full terminal job control (fg and bg).
Foreground process-group handoff and stopped-job management.

Background jobs are tracked by PID or process-group leader.

Built-in commands execute in the parent process so that commands such as cd can modify the shell's working directory. Built-ins in pipelines currently execute as external commands and are therefore unavailable as pipeline stages.

The priority command may require elevated privileges to increase process priority by lowering the nice value.

Virtual filesystem filenames are restricted to simple names to prevent path traversal.

Project Structure
text
MyShell-Pro/
│
├── examples/
│   └── demo.ms
│
├── virtual_fs/
│
├── Makefile
├── README.md
└── source files


Note: Update this structure to match the actual files and directories in your repository.

Learning Objectives

This project explores several fundamental operating system concepts:

Process creation and management.
System calls and process execution.
Inter-process communication through pipes.
File descriptors and I/O redirection.
Background process management.
Linux process information through /proc.
Filesystem operations and basic sandboxing.
Memory management and debugging in C.
Author

Your Name: Agha Ahmed Khan

GitHub: liluzigobrr

License

Specify the license under which this project is distributed.
