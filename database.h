// All MySQL work is here
#pragma once
#include <mysql.h>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
using namespace std;

class Database {
    MYSQL* conn = nullptr;
public:
    bool connect() {
        const char* user = getenv("DB_USER");
        const char* pass = getenv("DB_PASS");
        conn = mysql_init(nullptr);
        if (!mysql_real_connect(conn, "127.0.0.1", user ? user : "root",
                                pass ? pass : "", "task_scheduler", 3306, nullptr, 0)) {
            cerr << "Database error: " << mysql_error(conn) << "\n";
            return false;
        }
        return true;
    }
    ~Database() { if (conn) mysql_close(conn); }

    // For INSERT, UPDATE, DELETE
    bool run(const string& sql) {
        if (mysql_query(conn, sql.c_str()) != 0) {
            cerr << "SQL error: " << mysql_error(conn) << "\n";
            return false;
        }
        return true;
    }

    // For SELECT: returns rows of text
    vector<vector<string>> select(const string& sql) {
        vector<vector<string>> rows;
        if (!run(sql)) return rows;
        MYSQL_RES* result = mysql_store_result(conn);
        if (!result) return rows;
        unsigned cols = mysql_num_fields(result);
        while (MYSQL_ROW row = mysql_fetch_row(result)) {
            vector<string> r;
            for (unsigned i = 0; i < cols; i++) r.push_back(row[i] ? row[i] : "");
            rows.push_back(r);
        }
        mysql_free_result(result);
        return rows;
    }

    // Makes user text safe to put inside SQL
    string safe(const string& s) {
        string out(s.size() * 2 + 1, '\0');
        out.resize(mysql_real_escape_string(conn, &out[0], s.c_str(), s.size()));
        return out;
    }
};
