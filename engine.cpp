// C++ engine program
#include "engine.h"

// Stop with an error message
void fail(const string& message) {
    cerr << message << endl;
    exit(1);
}

// Text to number, checking the range
int number(const string& text, int low, int high) {
    int x = atoi(text.c_str());

    if (text.empty() || x < low || x > high) {
        fail("Check the values you entered");
    }

    return x;
}

// Text -> JSON string
string quote(const string& s) {
    string out = "\"";

    for (unsigned char c : s) {
        if (c == '"' || c == '\\') {
            out += '\\';
            out += c;
        } else if (c < 32) {
            out += ' ';
        } else {
            out += c;
        }
    }

    out += "\"";
    return out;
}

// Rows from the database -> JSON array of arrays
string rowsToJson(const vector<vector<string>>& rows) {
    string out = "[";

    for (size_t i = 0; i < rows.size(); i++) {
        if (i > 0) {
            out += ",";
        }
        out += "[";

        for (size_t j = 0; j < rows[i].size(); j++) {
            if (j > 0) {
                out += ",";
            }
            out += quote(rows[i][j]);
        }

        out += "]";
    }

    out += "]";
    return out;
}

int main(int argc, char* argv[]) {
    vector<string> arg(argv + 1, argv + argc);

    if (arg.empty()) {
        fail("Missing command");
    }

    Database db;
    if (!db.connect()) {
        return 1;
    }

    const string command = arg[0];

    if (command == "state") {
        cout << "{\"tasks\":" << rowsToJson(db.select(
                    "SELECT id, name, priority, arrival_ms, burst_ms, status, start_ms, finish_ms "
                    "FROM tasks ORDER BY id"))
             << ",\"log\":" << rowsToJson(db.select(
                    "SELECT worker, task_id, start_ms, end_ms FROM run_log ORDER BY id"))
             << "}" << endl;
    }
    else if (command == "add" && arg.size() == 5) {
        if (arg[1].empty() || arg[1].size() > 100) {
            fail("Check the task name");
        }

        int priority = number(arg[2], 1, 10);
        int arrival = number(arg[3], 0, 10000);
        int burst = number(arg[4], 1, 10000);

        bool ok = db.run("INSERT INTO tasks(name, priority, arrival_ms, burst_ms) VALUES('" +
                         db.safe(arg[1]) + "'," + to_string(priority) + "," +
                         to_string(arrival) + "," + to_string(burst) + ")");
        if (!ok) {
            return 1;
        }
    }
    else if (command == "delete" && arg.size() == 2) {
        int id = number(arg[1], 1, 1000000000);
        db.run("DELETE FROM tasks WHERE id=" + to_string(id));
    }
    else if (command == "reset") {
        db.run("UPDATE tasks SET status='pending', start_ms=NULL, finish_ms=NULL");
        db.run("DELETE FROM run_log");
    }
    else if (command == "run" && arg.size() == 4) {
        int algorithm = number(arg[1], 1, 4);
        int quantum = number(arg[2], 50, 5000);
        int workers = number(arg[3], 1, 4);

        if (db.select("SELECT id FROM tasks WHERE status<>'done'").empty()) {
            fail("No pending tasks. Press Reset first");
        }

        Engine engine(db, algorithm, quantum, workers);
        engine.run();
    }
    else {
        fail("Unknown command");
    }

    return 0;
}