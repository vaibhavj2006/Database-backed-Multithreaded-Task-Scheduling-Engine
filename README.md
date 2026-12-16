# Database-backed Multithreaded Task Scheduling Engine

    Browser <-> server.js (JavaScript) <-> engine (C++) <-> MySQL
                                              |
              producer -> ready queue -> scheduler -> worker threads

## Run it on Windows (Visual Studio 2022)

Needs: the "Desktop development with C++" workload, MySQL Server (Complete setup) and Node.js.
In the Developer Command Prompt, inside this folder:

    "C:\Program Files\MySQL\MySQL Server 8.4\bin\mysql.exe" -u root -p < schema.sql
    build.bat
    run.bat

Then open http://localhost:8080.

## Run it on Ubuntu

    sudo apt install g++ make pkg-config nodejs mysql-server libmysqlclient-dev
    sudo service mysql start
    sudo mysql < schema.sql
    sudo mysql -e "CREATE USER IF NOT EXISTS 'student'@'127.0.0.1' IDENTIFIED BY 'student123'; GRANT ALL ON task_scheduler.* TO 'student'@'127.0.0.1';"
    make
    DB_USER=student DB_PASS=student123 node server.js

Then open http://localhost:8080. Stop with Ctrl+C.

## Files

| File | Language | What it does |
|---|---|---|
| index.html | HTML, CSS, JS | Frontend: the dashboard |
| server.js | JavaScript | Backend: passes web requests to the engine |
| engine.cpp | C++ | Commands: add, delete, reset, run, state |
| engine.h | C++ | Producer and worker threads |
| scheduler.h | C++ | FCFS, SJF, Priority, Round Robin |
| sync.h | C++ | Our own lock and semaphore |
| database.h | C++ | MySQL queries |
| schema.sql | SQL | Tables and sample tasks |

## OS concepts used

Multithreading, CPU scheduling and scheduling criteria, critical section,
test-and-set lock, semaphore, producer-consumer problem.
The web server also starts the C++ engine as a separate process and reads
its output through a pipe (inter-process communication).

## Viva questions

1. Why lock the ready queue? Two workers could take the same task.
2. Why a semaphore? It counts ready tasks, so a worker proceeds only when there is one.
3. Drawback of our lock? Busy waiting: it uses CPU while waiting.
4. Is SJF preemptive here? No. A running task finishes first. Priority is also non-preemptive.
5. What does JavaScript do? Only the web server. All OS logic is in C++.

Run only one copy at a time.
