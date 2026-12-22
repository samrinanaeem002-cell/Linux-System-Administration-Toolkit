/*
 * =====================================================
 *   LINUX SYSTEM ADMINISTRATION TOOLKIT
 *   Operating Systems - Major Project (beginner version)
 * =====================================================
 *   Build :  g++ -Wall -o toolkit main.cpp
 *   Run   :  ./toolkit
 *
 *   How this file is organized:
 *     PART A  - small helper functions
 *     PART B  - the 7 modules (one function each)
 *     PART C  - advanced features + integration challenge
 *     PART D  - main() with the menu
 *
 *   Tip: when you see  cout << ... << endl  the "endl" prints the line
 *   AND flushes it. We use it everywhere so output never gets mixed up
 *   after fork().
 */

#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <cerrno>
#include <cctype>
#include <ctime>
#include <csignal>
#include <unistd.h>      // fork(), exec..(), getpid(), sleep()
#include <sys/stat.h>    // mkdir(), chmod(), stat()
#include <sys/wait.h>    // wait(), waitpid()
using namespace std;


/* =====================================================
 *  PART A: SMALL HELPER FUNCTIONS
 * ===================================================== */

// Runs a Linux command, exactly like typing it in the terminal.
void run(string command) {
    int result = system(command.c_str());
    (void)result;                         // we do not need the result here
}

// Prints a label and then runs a command (so the answer appears next to the label).
void show(string label, string command) {
    cout << label << flush;
    run(command);
}

// Saves a message with the date and time in the file toolkit.log
void writeLog(string message) {
    ofstream logFile("toolkit.log", ios::app);   // ios::app = add to the end
    time_t now = time(0);
    char timeText[50];
    strftime(timeText, sizeof(timeText), "%Y-%m-%d %H:%M:%S", localtime(&now));
    logFile << "[" << timeText << "] " << message << endl;
}

// Shows a question, reads what the user types, and returns it.
string ask(string question) {
    string answer;
    cout << question;
    if (!getline(cin, answer)) {          // happens if the user presses Ctrl+D
        cout << "\nGoodbye!" << endl;
        exit(0);
    }
    // remove spaces at the start and end
    while (!answer.empty() && (answer[answer.length() - 1] == ' ' ||
                               answer[answer.length() - 1] == '\r'))
        answer.erase(answer.length() - 1);
    while (!answer.empty() && answer[0] == ' ')
        answer.erase(0, 1);
    return answer;
}

// Asks for a number. Returns -1 if the user typed letters or nothing.
int askNumber(string question) {
    string text = ask(question);
    if (text.empty() || text.length() > 9) return -1;
    for (int i = 0; i < (int)text.length(); i++) {
        if (text[i] < '0' || text[i] > '9') return -1;
    }
    return stoi(text);                    // turn the text into a number
}

// Checks that a file name is simple and stays INSIDE the project folder.
bool isSafeName(string name) {
    if (name.empty()) return false;
    if (name[0] == '/' || name[0] == '-') return false;       // no full paths
    if (name.find("..") != string::npos) return false;        // no going up a folder
    for (int i = 0; i < (int)name.length(); i++) {
        char c = name[i];
        bool allowed = isalnum((unsigned char)c) || c == '.' || c == '_' || c == '-' || c == '/';
        if (!allowed) return false;
    }
    return true;
}

// Asks for a file name. Returns "" (empty) if the name is not allowed.
string askFileName(string question) {
    string name = ask(question);
    if (!isSafeName(name)) {
        cout << "Error: invalid name. Use only letters, digits, . _ - /  (no spaces)." << endl;
        return "";
    }
    return name;
}

// Does this file or folder exist?
bool fileExists(string name) {
    struct stat info;                     // 'info' will hold details about the file
    return stat(name.c_str(), &info) == 0;
}

// Copies a file using the Linux "cp" command. Returns true if it worked.
bool copyFile(string from, string to) {
    int result = system(("cp " + from + " " + to).c_str());
    return result == 0;                   // 0 means success
}

// Returns the permissions of a file as 3 digits, like "644". Returns "" on error.
string getPermissions(string name) {
    struct stat info;
    if (stat(name.c_str(), &info) != 0) return "";
    char text[10];
    snprintf(text, sizeof(text), "%03o", (unsigned)(info.st_mode & 0777));
    return string(text);
}

// Shows how a child process ended.
void printExitStatus(int status) {
    if (WIFEXITED(status))
        cout << "Child Exit Status: " << WEXITSTATUS(status) << endl;
    else
        cout << "Child did not exit normally." << endl;
}


/* =====================================================
 *  PART B: THE 7 MODULES
 * ===================================================== */

/* ---------- MODULE 1: System Information ---------- */
void systemInformation() {
    cout << "\n-------- SYSTEM INFORMATION --------" << endl;
    show("Username: ",         "whoami");
    show("Operating System: ", "uname -sr");
    show("Date and Time: ",    "date");
    show("CPU Information: ",  "lscpu | grep 'Model name' | sed 's/Model name: *//'");
    cout << "\nMemory Usage:" << endl;
    run("free -h");
    cout << "\nDisk Usage:" << endl;
    run("df -h .");
    show("\nSystem Uptime: ", "uptime -p");
    cout << "\nSystem information displayed successfully!" << endl;
    writeLog("Displayed system information");
}


/* ---------- MODULE 2: Process Monitoring ---------- */
void processMonitoring() {
    cout << "\n-------- PROCESS MONITORING --------" << endl;
    cout << "1. Display Running Processes" << endl;
    cout << "2. Search for a Process" << endl;
    cout << "3. Terminate a Process" << endl;
    int choice = askNumber("Enter choice: ");

    if (choice == 1) {
        run("ps -eo pid,user,comm | head -n 20");     // first 20 processes
        writeLog("Displayed running processes");
    }
    else if (choice == 2) {
        string name = ask("Enter process name: ");
        if (!isSafeName(name)) {
            cout << "Error: invalid process name." << endl;
            return;
        }
        // pgrep finds processes by name and prints their PIDs
        int result = system(("pgrep -l " + name).c_str());
        if (result == 0) cout << "Process Found! (PID and name shown above)" << endl;
        else             cout << "Process not found: " << name << endl;
        writeLog("Searched for process " + name);
    }
    else if (choice == 3) {
        int pid = askNumber("Enter the PID to terminate: ");
        if (pid <= 1) {
            cout << "Error: enter a valid PID (a number bigger than 1)." << endl;
            return;
        }
        if (pid == getpid() || pid == getppid()) {
            cout << "Error: you cannot terminate this toolkit or its terminal." << endl;
            return;
        }
        // kill() sends a "please stop" signal (SIGTERM) to the process
        if (kill(pid, SIGTERM) == 0) {
            cout << "Process " << pid << " terminated (signal sent)." << endl;
            writeLog("Terminated process " + to_string(pid));
        }
        else if (errno == ESRCH) cout << "Error: process " << pid << " does not exist." << endl;
        else if (errno == EPERM) cout << "Error: permission denied. Cannot terminate it." << endl;
        else                     cout << "Error: " << strerror(errno) << endl;
    }
    else {
        cout << "Invalid choice!" << endl;
    }
}


/* ---------- MODULE 3: File and Directory Management ---------- */
void fileManagement() {
    cout << "\n-------- FILE MANAGEMENT --------" << endl;
    cout << "1. Create File" << endl;
    cout << "2. Create Directory" << endl;
    cout << "3. Copy File" << endl;
    cout << "4. Rename File" << endl;
    cout << "5. Delete File" << endl;
    cout << "6. List Files" << endl;
    cout << "7. Display File Information" << endl;
    int choice = askNumber("Enter choice: ");

    if (choice == 1) {                                    // ----- create file
        string name = askFileName("Enter file name: ");
        if (name == "") return;
        if (fileExists(name)) {
            cout << "Error: '" << name << "' already exists." << endl;
            return;
        }
        ofstream file(name.c_str());                      // creates the file
        if (!file) { cout << "Error: could not create the file." << endl; return; }
        cout << "File created successfully!" << endl;
        writeLog("Created file " + name);
    }
    else if (choice == 2) {                               // ----- create directory
        string name = askFileName("Enter directory name: ");
        if (name == "") return;
        if (fileExists(name)) {
            cout << "Error: '" << name << "' already exists." << endl;
            return;
        }
        if (mkdir(name.c_str(), 0755) == 0) {
            cout << "Directory created successfully!" << endl;
            writeLog("Created directory " + name);
        } else {
            cout << "Error: " << strerror(errno) << endl;
        }
    }
    else if (choice == 3) {                               // ----- copy file
        string from = askFileName("Enter file to copy: ");
        if (from == "") return;
        if (!fileExists(from)) { cout << "Error: file not found." << endl; return; }
        string to = askFileName("Enter name for the copy: ");
        if (to == "") return;
        if (fileExists(to)) { cout << "Error: '" << to << "' already exists." << endl; return; }
        if (copyFile(from, to)) {
            cout << "File copied successfully!" << endl;
            writeLog("Copied " + from + " to " + to);
        } else {
            cout << "Error: copy failed." << endl;
        }
    }
    else if (choice == 4) {                               // ----- rename file
        string oldName = askFileName("Enter current name: ");
        if (oldName == "") return;
        if (!fileExists(oldName)) { cout << "Error: file not found." << endl; return; }
        string newName = askFileName("Enter new name: ");
        if (newName == "") return;
        if (fileExists(newName)) { cout << "Error: '" << newName << "' already exists." << endl; return; }
        if (rename(oldName.c_str(), newName.c_str()) == 0) {
            cout << "File renamed successfully!" << endl;
            writeLog("Renamed " + oldName + " to " + newName);
        } else {
            cout << "Error: " << strerror(errno) << endl;
        }
    }
    else if (choice == 5) {                               // ----- delete file
        string name = askFileName("Enter file to delete: ");
        if (name == "") return;
        if (!fileExists(name)) { cout << "Error: file not found." << endl; return; }
        if (ask("Are you sure? (y/n): ") != "y") { cout << "Cancelled." << endl; return; }
        if (remove(name.c_str()) == 0) {
            cout << "File deleted successfully!" << endl;
            writeLog("Deleted " + name);
        } else {
            cout << "Error: " << strerror(errno) << endl;
        }
    }
    else if (choice == 6) {                               // ----- list files
        string folder = ask("Enter folder (press Enter for current folder): ");
        if (folder == "") folder = ".";
        if (!isSafeName(folder) || !fileExists(folder)) {
            cout << "Error: folder not found." << endl;
            return;
        }
        run("ls -l " + folder);
        writeLog("Listed folder " + folder);
    }
    else if (choice == 7) {                               // ----- file information
        string name = askFileName("Enter file name: ");
        if (name == "") return;
        if (!fileExists(name)) { cout << "Error: file not found." << endl; return; }
        run("stat " + name);
        writeLog("Showed information of " + name);
    }
    else {
        cout << "Invalid choice!" << endl;
    }
}


/* ---------- MODULE 4: Process Creation using fork() ----------
 * fork() makes a copy of the running program.
 *   - In the PARENT, fork() returns the child's PID (a number > 0).
 *   - In the CHILD,  fork() returns 0.
 * So "if (pid == 0)" is the code that only the child runs.
 */
void processCreation() {
    cout << "\n-------- PROCESS CREATION --------" << endl;
    cout << "Creating child processes..." << endl;
    cout << "Parent PID: " << getpid() << endl;

    // ----- Child 1 -----
    pid_t child1 = fork();
    if (child1 < 0) { cout << "Error: fork() failed." << endl; return; }
    if (child1 == 0) {
        // This part runs ONLY in child 1. Task: add the numbers 1 to 100.
        cout << "Child 1 PID: " << getpid() << endl;
        int sum = 0;
        for (int i = 1; i <= 100; i++) sum = sum + i;
        sleep(1);
        cout << "Child 1: Sum of 1 to 100 = " << sum << endl;
        cout << "Child 1: Task completed." << endl;
        exit(0);                          // the child MUST exit (not go back to the menu)
    }

    // ----- Child 2 -----
    pid_t child2 = fork();
    if (child2 < 0) { cout << "Error: fork() failed." << endl; waitpid(child1, NULL, 0); return; }
    if (child2 == 0) {
        // This part runs ONLY in child 2. A different task: squares of 1 to 5.
        cout << "Child 2 PID: " << getpid() << endl;
        sleep(2);
        cout << "Child 2: Squares of 1 to 5 =";
        for (int i = 1; i <= 5; i++) cout << " " << i * i;
        cout << endl;
        cout << "Child 2: Task completed." << endl;
        exit(0);
    }

    // ----- Parent -----
    cout << "Parent: I am waiting for my two children..." << endl;
    waitpid(child1, NULL, 0);             // wait for child 1 to finish
    waitpid(child2, NULL, 0);             // wait for child 2 to finish
    cout << "Parent: Both child processes completed." << endl;
    writeLog("Created two child processes with fork()");
}


/* ---------- MODULE 5: Process Execution using exec() ----------
 * exec() REPLACES the current program with a new program.
 * So we first fork(), and let the CHILD be replaced. The toolkit (parent) stays alive.
 */
void processExecution() {
    cout << "\n-------- PROCESS EXECUTION --------" << endl;
    cout << "1. Run a program with exec() (works)" << endl;
    cout << "2. Try exec() with a program that does not exist (fails)" << endl;
    int choice = askNumber("Enter choice: ");
    if (choice != 1 && choice != 2) { cout << "Invalid choice!" << endl; return; }

    cout << "Before exec() call" << endl;
    pid_t pid = fork();
    if (pid < 0) { cout << "Error: fork() failed." << endl; return; }

    if (pid == 0) {
        // ----- child -----
        cout << "Executing another program..." << endl;
        if (choice == 1)
            execlp("echo", "echo", "Hello from the executed program!", (char *)NULL);
        else
            execlp("no_such_program", "no_such_program", (char *)NULL);

        // If exec() worked, the old program is gone and this code NEVER runs.
        // We only get here when exec() FAILED.
        cout << "This line is after exec(). You only see it when exec() fails!" << endl;
        cout << "exec failed: " << strerror(errno) << endl;
        exit(1);
    }

    // ----- parent -----
    int status;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0)
        cout << "Execution completed." << endl;
    else
        cout << "Execution failed, but the error was handled correctly." << endl;

    cout << "\nWhy do lines after a successful exec() not run?" << endl;
    cout << "Because exec() replaces the whole program with the new one." << endl;
    cout << "The old code is gone. The lines after exec() run only if exec() fails." << endl;
    writeLog("exec() demonstration");
}


/* ---------- MODULE 6: Termination and Synchronization ---------- */

// The child ends with exit(code). The parent waits and reads that code.
void exitDemo(int code, bool useWaitpid) {
    cout << "Parent: Waiting for child..." << endl;
    pid_t pid = fork();
    if (pid < 0) { cout << "Error: fork() failed." << endl; return; }
    if (pid == 0) {
        cout << "Child: Performing task..." << endl;
        sleep(1);
        cout << "Child: Task completed." << endl;
        cout << "Child: Terminating." << endl;
        exit(code);                       // exit(0) = success, exit(1) = error
    }
    int status;
    if (useWaitpid) waitpid(pid, &status, 0);   // wait for this ONE child
    else            wait(&status);              // wait for ANY child
    cout << "Parent: Child process finished." << endl;
    printExitStatus(status);
    writeLog("exit(" + to_string(code) + ") demonstration");
}

// ORPHAN = the parent ends BEFORE the child.
void orphanDemo() {
    cout << "Creating an orphan process..." << endl;
    pid_t middle = fork();                // 'middle' will be the parent that ends early
    if (middle < 0) { cout << "Error: fork() failed." << endl; return; }
    if (middle == 0) {
        pid_t orphan = fork();            // 'orphan' is the child that loses its parent
        if (orphan < 0) exit(1);
        if (orphan == 0) {
            cout << "Orphan child: my parent PID is " << getppid() << endl;
            sleep(3);
            cout << "Orphan child: my parent PID is now " << getppid()
                 << " (adopted by init/systemd)" << endl;
            exit(0);
        }
        sleep(1);
        cout << "Parent: I am ending now WITHOUT waiting for my child." << endl;
        exit(0);
    }
    waitpid(middle, NULL, 0);             // the toolkit only cleans up the 'middle' process
    sleep(3);                             // wait so the orphan can print its message
    cout << "The child is now an orphan: Linux gave it a new parent." << endl;
    writeLog("Orphan process demonstration");
}

// ZOMBIE = the child has ended, but the parent has not called wait() yet.
void zombieDemo() {
    cout << "Creating a zombie process..." << endl;
    pid_t pid = fork();
    if (pid < 0) { cout << "Error: fork() failed." << endl; return; }
    if (pid == 0) {
        cout << "Child: I am finishing right now." << endl;
        exit(0);
    }
    cout << "Parent: I am NOT calling wait() yet. Child PID = " << pid << endl;
    sleep(1);
    string command = "ps -o pid,ppid,stat,comm -p " + to_string(pid);
    run(command);
    cout << "Look at STAT: the letter Z means ZOMBIE." << endl;
    waitpid(pid, NULL, 0);                // now the parent collects the child
    cout << "\nParent: wait() called. The zombie is gone:" << endl;
    run(command);
    writeLog("Zombie process demonstration");
}

void explainTermination() {
    cout << "\n--- Normal vs Orphan vs Zombie ---" << endl;
    cout << "NORMAL: child finishes with exit(), parent calls wait() and reads the status." << endl;
    cout << "ORPHAN: the PARENT ends first. The child keeps running and Linux" << endl;
    cout << "        gives it a new parent (init/systemd)." << endl;
    cout << "ZOMBIE: the CHILD ends first but the parent never calls wait()." << endl;
    cout << "        The child is dead but still listed in the process table (state Z)." << endl;
    cout << "exit(0) means success. exit(1) (any non-zero) means an error." << endl;
}

void processSynchronization() {
    cout << "\n-------- PROCESS SYNCHRONIZATION --------" << endl;
    cout << "1. Normal termination: exit(0) and wait()" << endl;
    cout << "2. Error termination: exit(1) and waitpid()" << endl;
    cout << "3. Orphan process" << endl;
    cout << "4. Zombie process" << endl;
    cout << "5. Explain the difference" << endl;
    int choice = askNumber("Enter choice: ");

    if      (choice == 1) exitDemo(0, false);
    else if (choice == 2) exitDemo(1, true);
    else if (choice == 3) orphanDemo();
    else if (choice == 4) zombieDemo();
    else if (choice == 5) explainTermination();
    else                  cout << "Invalid choice!" << endl;
}


/* ---------- MODULE 7: File Permissions ---------- */
void filePermissions() {
    cout << "\n-------- FILE PERMISSIONS --------" << endl;
    string name = askFileName("Enter file name: ");
    if (name == "") return;
    if (!fileExists(name)) { cout << "Error: file not found." << endl; return; }

    cout << "Current Permissions: " << getPermissions(name) << endl;
    cout << "\nr = read (4), w = write (2), x = execute (1)." << endl;
    cout << "The 3 digits are for: owner, group, others. Examples:" << endl;
    cout << "  755 = owner rwx, group r-x, others r-x  (programs)" << endl;
    cout << "  644 = owner rw-, group r--, others r--  (normal files)" << endl;
    cout << "  700 = owner rwx, group ---, others ---  (private)\n" << endl;

    string text = ask("Enter new permissions: ");
    // check: exactly 3 characters and each one is a digit from 0 to 7
    bool valid = (text.length() == 3);
    for (int i = 0; i < (int)text.length(); i++) {
        if (text[i] < '0' || text[i] > '7') valid = false;
    }
    if (!valid) {
        cout << "Error: type exactly 3 digits (each 0-7), for example 644." << endl;
        return;
    }

    int mode = strtol(text.c_str(), NULL, 8);        // read the text as an octal number
    if (chmod(name.c_str(), mode) != 0) {
        cout << "Error: could not change permissions: " << strerror(errno) << endl;
        return;
    }
    cout << "Permissions updated successfully!" << endl;
    cout << "New Permissions: " << getPermissions(name) << endl;
    writeLog("Changed permissions of " + name + " to " + text);
}


/* =====================================================
 *  PART C: ADVANCED FEATURES + INTEGRATION CHALLENGE
 * ===================================================== */

// Challenge 1: System Health Report
void healthReport() {
    cout << "\n-------- SYSTEM HEALTH REPORT --------" << endl;
    cout << "CPU:" << endl;      run("lscpu | grep 'Model name'");
    cout << "\nMemory:" << endl; run("free -h");
    cout << "\nDisk:" << endl;   run("df -h .");
    show("\nUptime: ", "uptime -p");
    writeLog("Generated system health report");
}

// Challenge 2: Automatic Backup (copy a file into the Backup folder)
bool backupFile(string name) {
    if (!fileExists(name)) {
        cout << "Error: file '" << name << "' not found." << endl;
        return false;
    }
    mkdir("Backup", 0755);                // creates the folder (does nothing if it exists)

    // get only the file name, without the folder (StudentRecords/student.txt -> student.txt)
    string justName = name;
    size_t slash = name.find_last_of('/');
    if (slash != string::npos) justName = name.substr(slash + 1);

    string backupName = "Backup/" + justName + ".bak";
    if (copyFile(name, backupName)) {
        cout << "Backup created successfully: " << backupName << endl;
        writeLog("Backup of " + name);
        return true;
    }
    cout << "Error: backup failed." << endl;
    return false;
}

// Challenge 4: Execution Log (every operation is written by writeLog())
void viewLog() {
    ifstream logFile("toolkit.log");
    if (!logFile) { cout << "No log yet." << endl; return; }
    cout << "\n-------- EXECUTION LOG --------" << endl;
    string line;
    while (getline(logFile, line)) cout << line << endl;
}

// Challenge 5: Permission Analyzer
string yesNo(bool value) {
    if (value) return "Yes";
    return "No";
}

void showWho(string who, char digit) {
    int d = digit - '0';                  // '6' -> 6
    // 4 = read, 2 = write, 1 = execute
    cout << who << " read=" << yesNo((d & 4) != 0)
         << "  write=" << yesNo((d & 2) != 0)
         << "  execute=" << yesNo((d & 1) != 0) << endl;
}

void permissionAnalyzer() {
    string name = askFileName("Enter file name: ");
    if (name == "") return;
    if (!fileExists(name)) { cout << "Error: file not found." << endl; return; }
    string perm = getPermissions(name);   // for example "644"
    cout << "Permissions of " << name << " = " << perm << endl;
    showWho("Owner :", perm[0]);
    showWho("Group :", perm[1]);
    showWho("Others:", perm[2]);
    writeLog("Permission analyzer used on " + name);
}

// Integration Challenge: Student File Processing System
void integrationChallenge() {
    cout << "\n---- INTEGRATION CHALLENGE: Student File Processing ----" << endl;
    string folder = "StudentRecords";
    string file = folder + "/student.txt";

    // Step 1: create the directory
    if (mkdir(folder.c_str(), 0755) == 0)
        cout << "Step 1: Directory " << folder << " created." << endl;
    else if (errno == EEXIST)
        cout << "Step 1: Directory " << folder << " already exists. Continuing." << endl;
    else {
        cout << "Step 1 failed: " << strerror(errno) << endl;
        return;
    }

    // Step 2: create the file
    ofstream student(file.c_str());
    if (!student) { cout << "Step 2 failed: cannot create file." << endl; return; }
    student << "Student Record" << endl;
    student << "Name: Student Name" << endl;
    student.close();
    cout << "Step 2: File " << file << " created." << endl;

    // Step 3: set permission 644
    if (chmod(file.c_str(), 0644) != 0) {
        cout << "Step 3 failed: " << strerror(errno) << endl;
        return;
    }
    cout << "Step 3: Permission set to 644." << endl;

    // Step 4: create a child with fork()
    cout << "Step 4: Creating a child process with fork()..." << endl;
    pid_t pid = fork();
    if (pid < 0) { cout << "fork() failed." << endl; return; }

    if (pid == 0) {
        // Step 5: the child runs a separate program with exec()
        cout << "Step 5: Child (PID " << getpid() << ") runs 'ls -l' using exec()..." << endl;
        execlp("ls", "ls", "-l", file.c_str(), (char *)NULL);
        cout << "exec failed: " << strerror(errno) << endl;
        exit(1);
    }

    // Step 6: the parent waits for the child
    cout << "Step 6: Parent is waiting for the child..." << endl;
    int status;
    waitpid(pid, &status, 0);

    // Step 7: show the final process status
    cout << "Step 7: Child process " << pid << " finished. ";
    printExitStatus(status);

    // Step 8: back up the student file
    cout << "Step 8: Creating a backup..." << endl;
    if (backupFile(file))
        cout << "\nIntegration Challenge completed successfully!" << endl;
    writeLog("Integration challenge executed");
}

void advancedFeatures() {
    cout << "\n-------- ADVANCED FEATURES --------" << endl;
    cout << "1. System Health Report" << endl;
    cout << "2. Automatic Backup" << endl;
    cout << "3. View Execution Log" << endl;
    cout << "4. Permission Analyzer" << endl;
    cout << "5. Integration Challenge (Student File Processing)" << endl;
    cout << "6. Back to main menu" << endl;
    int choice = askNumber("Enter choice: ");

    if (choice == 1) healthReport();
    else if (choice == 2) {
        string name = askFileName("Enter file to back up: ");
        if (name != "") backupFile(name);
    }
    else if (choice == 3) viewLog();
    else if (choice == 4) permissionAnalyzer();
    else if (choice == 5) integrationChallenge();
    else if (choice == 6) return;
    else cout << "Invalid choice!" << endl;
}


/* =====================================================
 *  PART D: MAIN MENU
 * ===================================================== */
int main() {
    writeLog("Toolkit started");

    while (true) {                        // repeat forever, until the user chooses 9
        cout << "\n========================================" << endl;
        cout << " LINUX SYSTEM ADMINISTRATION TOOLKIT" << endl;
        cout << "========================================" << endl;
        cout << "1. System Information" << endl;
        cout << "2. Process Monitoring" << endl;
        cout << "3. File and Directory Management" << endl;
        cout << "4. Process Creation (fork)" << endl;
        cout << "5. Process Execution (exec)" << endl;
        cout << "6. Process Termination and Synchronization" << endl;
        cout << "7. File Permissions Management" << endl;
        cout << "8. Advanced Features" << endl;
        cout << "9. Exit" << endl;

        int choice = askNumber("Enter your choice: ");

        if      (choice == 1) systemInformation();
        else if (choice == 2) processMonitoring();
        else if (choice == 3) fileManagement();
        else if (choice == 4) processCreation();
        else if (choice == 5) processExecution();
        else if (choice == 6) processSynchronization();
        else if (choice == 7) filePermissions();
        else if (choice == 8) advancedFeatures();
        else if (choice == 9) {
            writeLog("Toolkit closed");
            cout << "Goodbye!" << endl;
            return 0;
        }
        else cout << "Invalid choice! Please enter a number from 1 to 9." << endl;
    }
}

