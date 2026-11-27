# Simple Unix Shell

A lightweight UNIX command-line interpreter (shell) written in C, providing process lifecycle management, foreground/background execution, file redirection, inter-process communication pipelines, command history, and built-in commands.

**Maintained & Extended by:** [Naguru Sai Manoj Bhargav](https://github.com/ManojBhargav77)  
**Repository:** [github.com/ManojBhargav77/Simple_Shell](https://github.com/ManojBhargav77/Simple_Shell)

---

## 👥 Credits and My Changes

This repository is an extension of the open-source UNIX shell implementation originally authored by **Le Nhut Nam** and **Dang-Khoa Doan**.

### My Contributions & Bug Fixes (Naguru Sai Manoj Bhargav):
1. **Fixed `>>` Append Redirection:** Corrected file descriptor handling from checking `access(dir[0])` (which checked the string `">>"` instead of the target file path) to properly opening with `open(dir[1], O_WRONLY | O_CREAT | O_APPEND, 0644)`.
2. **Fixed Pipe Buffer Sizing:** Expanded `PIPE_SIZE` to match `BUFFER_SIZE` (64) to eliminate buffer overflow risks when piping commands with multiple arguments.
3. **Asynchronous Zombie Process Reaping:** Implemented a non-blocking `SIGCHLD` handler with `waitpid(-1, NULL, WNOHANG)` to reap background processes (`&`) automatically and prevent zombie processes from lingering.
4. **Signal Handling:** Configured `SIGINT` (Ctrl+C) to be ignored in the parent shell so background/foreground commands can be interrupted without killing the shell process itself.
5. **Empty Line & EOF Stability:** Added robust bounds checking for empty strings and EOF inputs, preventing segmentation faults.
6. **Exit Code Propagation:** Propagated failure exit code (`127`) and formatted error messages when `execvp` fails.
7. **Cleaned Codebase Documentation:** Translated all comments to English and standardized formatting.

---

## 🌟 Key Features

- **Process Execution:** Spawns and manages isolated child processes using `fork()`, replaces executable images using `execvp()`, and collects process exit codes using `waitpid()`.
- **Foreground & Background Execution:** Run foreground commands or execute tasks concurrently in the background by appending `&`. Background child processes are automatically reaped using a non-blocking `SIGCHLD` signal handler to eliminate zombie processes.
- **I/O Redirection:**
  - Input redirection (`<`): redirects standard input (`STDIN_FILENO`) from a file using `open()` and `dup2()`.
  - Output redirection (`>`): overwrites/truncates standard output (`STDOUT_FILENO`) to a file using `open()` with `O_TRUNC` and `dup2()`.
  - Append redirection (`>>`): appends standard output to a file using `open()` with `O_APPEND` and `dup2()`.
- **Inter-Process Communication (Pipes):** Chained execution of two commands using `pipe()`, correctly wiring standard output of the producer process to standard input of the consumer process, with proper closure of unused file descriptors to prevent deadlocks on EOF.
- **Signal Handling:** Configures `SIGINT` (Ctrl+C) to be ignored in the parent shell while restoring default signal behaviors in child processes.
- **Command History:** Rerun the previous command immediately using `!!`.
- **Built-in Commands:**
  - `cd <path>`: Modifies the working directory of the shell process using `chdir()`.
  - `help`: Displays interactive help and command usage guidelines.
  - `exit`: Terminates the shell gracefully.

---

## 🛠️ Build and Run

### Prerequisites
- GCC / Clang
- POSIX-compliant environment (Linux / macOS / WSL)

### Compilation
```bash
cd src
make
```

### Running the Shell
```bash
./simple-shell
```

---

## 💻 Example Usage

```bash
# Execute standard command
ls -la

# Run process in background
sleep 10 &

# Redirect output to file
ls -l > out.txt

# Append output to file
echo "New line" >> out.txt

# Redirect input from file
sort < out.txt

# Pipe output between commands
ls -l | grep txt

# Re-run the last command from history
!!

# Built-in directory navigation
cd ..

# Built-in help
help

# Exit shell
exit
```

---

## 📜 License
This project is open-source under the [MIT License](LICENSE).  
Copyright (c) 2020 Le Nhut Nam.  
Modifications copyright (c) 2026 Naguru Sai Manoj Bhargav.
