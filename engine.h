// Multithreaded engine: the producer adds tasks to the ready queue,
// worker threads (our "CPUs") take them out and run them
#pragma once
#include <chrono>
#include <thread>
#include "database.h"
#include "scheduler.h"
#include "sync.h"

class Engine {
    Database& db;
    int algorithm, quantum, workers;
    vector<Task> ready;                  // ready queue (shared)
    vector<Task> done;                   // finished tasks (shared)
    int total = 0;
    int current[5] = {0};                // task on each worker (0 = idle)
    SpinLock queueLock;                  // protects ready and done
    SpinLock dbLock;                     // one thread uses MySQL at a time
    SpinLock printLock;                  // one thread prints at a time
    Semaphore items{0};                  // number of tasks in the ready queue
    chrono::steady_clock::time_point begin;

    int now() {                          // milliseconds since the run started
        return chrono::duration_cast<chrono::milliseconds>(
                   chrono::steady_clock::now() - begin).count();
    }

    void sleepMs(int ms) {
        this_thread::sleep_for(chrono::milliseconds(ms));
    }

    void addToReady(const Task& t) {
        queueLock.lock();
        ready.push_back(t);
        queueLock.unlock();
        publish();
        items.signal();
    }

    // Print what is happening right now as one line, read by the web server
    void publish() {
        printLock.lock();
        queueLock.lock();

        string line = "{\"workers\":[";
        for (int w = 1; w <= workers; w++) {
            if (w > 1) {
                line += ",";
            }
            line += to_string(current[w]);
        }

        line += "],\"queue\":[";
        for (size_t i = 0; i < ready.size(); i++) {
            if (i > 0) {
                line += ",";
            }
            line += to_string(ready[i].id);
        }

        queueLock.unlock();
        cout << line << "]}" << endl;
        printLock.unlock();
    }

    // PRODUCER: releases each task when its arrival time comes
    void producer(const vector<Task>& tasks) {
        for (const Task& t : tasks) {    // already sorted by arrival
            if (t.arrival > now()) {
                sleepMs(t.arrival - now());
            }
            addToReady(t);
        }
    }

    // CONSUMER
    void worker(int number) {
        mysql_thread_init();

        while (true) {
            items.wait();                // wait until a task is ready
            queueLock.lock();

            if (ready.empty()) {         // woken only to stop
                queueLock.unlock();
                break;
            }

            // ===================== WHICH TASK RUNS NEXT =====================
            int i = 0;                   // FCFS and ROUND_ROBIN: front of the queue

            if (algorithm == SJF) {      // smallest burst time
                for (int j = 1; j < (int)ready.size(); j++) {
                    if (ready[j].burst < ready[i].burst) {
                        i = j;
                    }
                }
            } else if (algorithm == PRIORITY) {   // smallest priority number
                for (int j = 1; j < (int)ready.size(); j++) {
                    if (ready[j].priority < ready[i].priority) {
                        i = j;
                    }
                }
            }

            Task t = ready[i];
            ready.erase(ready.begin() + i);
            current[number] = t.id;
            queueLock.unlock();

            int from = now();
            if (t.start == -1) {
                t.start = from;
            }
            string id = to_string(t.id);

            dbLock.lock();
            db.run("UPDATE tasks SET status='running' WHERE id=" + id);
            dbLock.unlock();
            publish();

            // ======================= HOW LONG IT RUNS =======================
            int slice = t.remaining;     // FCFS, SJF, PRIORITY: run until finished

            if (algorithm == ROUND_ROBIN) {
                if (slice > quantum) {   // Round Robin: at most one quantum
                    slice = quantum;
                }
            }

            sleepMs(slice);              // pretend to do the work
            t.remaining -= slice;
            int to = now();

            bool finished = false;
            if (t.remaining == 0) {
                finished = true;
                t.finish = to;
            }

            queueLock.lock();
            current[number] = 0;
            queueLock.unlock();
            publish();

            // Save the result in the database
            string status = "pending";
            string times = "";
            if (finished) {
                status = "done";
                times = ", start_ms=" + to_string(t.start) +
                        ", finish_ms=" + to_string(t.finish);
            }

            dbLock.lock();
            db.run("INSERT INTO run_log(task_id, worker, start_ms, end_ms) VALUES(" + id + "," +
                   to_string(number) + "," + to_string(from) + "," + to_string(to) + ")");
            db.run("UPDATE tasks SET status='" + status + "'" + times + " WHERE id=" + id);
            dbLock.unlock();

            if (!finished) {             // quantum over: back of the queue
                addToReady(t);
                continue;
            }

            queueLock.lock();
            done.push_back(t);
            bool allDone = false;
            if ((int)done.size() == total) {
                allDone = true;
            }
            queueLock.unlock();

            if (allDone) {               // wake every worker so it can stop
                for (int w = 0; w < workers; w++) {
                    items.signal();
                }
            }
        }

        mysql_thread_end();
    }

public:
    Engine(Database& d, int algo, int q, int w)
        : db(d), algorithm(algo), quantum(q), workers(w) {}

    void run() {
        db.run("DELETE FROM run_log");
        db.run("UPDATE tasks SET status='pending' WHERE status='running'");  // after a crash

        vector<Task> tasks;
        for (auto& r : db.select("SELECT id, priority, arrival_ms, burst_ms FROM tasks "
                                 "WHERE status='pending' ORDER BY arrival_ms, id")) {
            tasks.push_back({stoi(r[0]), stoi(r[1]), stoi(r[2]), stoi(r[3]), stoi(r[3])});
        }

        if (tasks.empty()) {
            return;
        }

        total = tasks.size();
        begin = chrono::steady_clock::now();

        vector<thread> pool;
        for (int i = 1; i <= workers; i++) {
            pool.emplace_back(&Engine::worker, this, i);
        }

        producer(tasks);

        for (thread& t : pool) {
            t.join();
        }
    }
};