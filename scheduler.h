// CPU scheduling algorithms, written by us
#pragma once
#include <vector>

struct Task {
    int id, priority, arrival, burst;    // times are in milliseconds
    int remaining;
    int start = -1, finish = 0;
};

enum Algorithm { FCFS = 1, SJF, PRIORITY, ROUND_ROBIN };

// Returns the position of the task that should run next
inline int chooseTask(const std::vector<Task>& ready, int algorithm) {
    int best = 0;                        // FCFS and Round Robin: front of the queue
    for (int i = 1; i < (int)ready.size(); i++) {
        if (algorithm == SJF && ready[i].burst < ready[best].burst) best = i;
        if (algorithm == PRIORITY && ready[i].priority < ready[best].priority) best = i;
    }
    return best;
}
