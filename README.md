# Simple Unix Shell

A lightweight UNIX command-line interpreter (shell) written in C, providing process lifecycle management, foreground/background execution, file redirection, inter-process communication pipelines, command history, and built-in commands.

**Author:** [Naguru Sai Manoj Bhargav](https://github.com/ManojBhargav77)  
**Repository:** [github.com/ManojBhargav77/Simple_Shell](https://github.com/ManojBhargav77/Simple_Shell)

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

## 🏗️ Architecture & Implementation Details

- **The REPL Loop:**
  1. Displays prompt with timestamp and current working directory.
  2. Reads input via `fgets()`.
  3. Parses input into tokens and detects background execution (`&`).
  4. Checks for built-ins (`cd`, `help`, `exit`) or history expansion (`!!`).
  5. Forks a child process, sets up redirection/pipes using `dup2()`, and invokes `execvp()`.
  6. The parent waits for completion unless background execution was specified.

---

## 📜 License
This project is open-source and licensed under the [MIT License](LICENSE).
