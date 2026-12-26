# MyShell Pro

A modular educational Unix-like command interpreter written in C for Kali Linux and other Linux distributions.

## Build and run
```bash
sudo apt update
sudo apt install build-essential
cd MyShell-Pro
make
./myshell
```
Run a script: `./myshell examples/demo.ms` (create your own `.ms` file).

## Features
- Interactive prompt and script-file mode
- External command execution using `fork`, `execvp`, and `waitpid`
- Pipelines (`|`) and input/output/append redirection (`<`, `>`, `>>`)
- Background execution (`&`) with a basic jobs list and nonblocking reaping
- Built-ins: `cd`, `pwd`, `help`, `history`, `clear`, `jobs`, `exit`
- File utilities: `mkdir`, `touch`, `cat`, `cp`, `mv`, `rm`, `chmod`
- Process listing from Linux `/proc` (`psmini [PID]`)
- Process nice-value inspection/change (`priority PID [VALUE]`)
- Sandboxed project-local mini filesystem: `vls`, `vcreate`, `vwrite`, `vread`, `vdelete`, `vinfo`
- Quoted arguments and backslash escaping

## Examples
```text
MyShell-Pro> pwd
MyShell-Pro> echo "hello world"
MyShell-Pro> cat README.md | grep Features
MyShell-Pro> echo hello > output.txt
MyShell-Pro> echo another >> output.txt
MyShell-Pro> sleep 10 &
MyShell-Pro> jobs
MyShell-Pro> psmini
MyShell-Pro> vcreate notes.txt
MyShell-Pro> vwrite notes.txt first note
MyShell-Pro> vread notes.txt
```

## Notes and limitations
This is a teaching shell, not a secure replacement for Bash. It intentionally supports a focused subset of shell syntax. It does not implement variable expansion, command substitution, globbing, terminal job control (`fg`/`bg`), full POSIX quoting rules, or shell scripting control flow. Background jobs are tracked by PID/process-group leader; terminal foreground process-group handoff and stopped-job management are not implemented. The `priority` command may require elevated privileges to increase process priority (lower nice value). Virtual filesystem names are restricted to simple filenames to prevent path traversal; data is stored under `virtual_fs/`.

Built-in commands are executed in the parent process so `cd` changes the shell's directory. Built-ins in pipelines currently execute as external commands and therefore are not available as pipeline stages.

## Validation
```bash
make test
valgrind --leak-check=full ./myshell
```
The automated tests cover startup, external execution, a pipeline, and output redirection. Run additional manual checks for the remaining features.
