CREATE DATABASE IF NOT EXISTS task_scheduler;
USE task_scheduler;

CREATE TABLE IF NOT EXISTS tasks (
    id         INT AUTO_INCREMENT PRIMARY KEY,
    name       VARCHAR(100) NOT NULL,
    priority   INT NOT NULL,                      -- 1 = highest
    arrival_ms INT NOT NULL DEFAULT 0,
    burst_ms   INT NOT NULL,
    status     VARCHAR(10) NOT NULL DEFAULT 'pending',
    start_ms   INT NULL,
    finish_ms  INT NULL
);

CREATE TABLE IF NOT EXISTS run_log (
    id       INT AUTO_INCREMENT PRIMARY KEY,
    task_id  INT NOT NULL,
    worker   INT NOT NULL,
    start_ms INT NOT NULL,
    end_ms   INT NOT NULL,
    FOREIGN KEY (task_id) REFERENCES tasks(id) ON DELETE CASCADE
);

-- Sample tasks, added only when the table is empty
INSERT INTO tasks (name, priority, arrival_ms, burst_ms)
SELECT * FROM (
    SELECT 'Backup database' AS name, 3 AS priority, 0 AS arrival_ms, 700 AS burst_ms UNION ALL
    SELECT 'Send emails',   2, 200, 400 UNION ALL
    SELECT 'Make report',   4, 400, 100 UNION ALL
    SELECT 'Resize images', 1, 500, 400
) AS sample
WHERE NOT EXISTS (SELECT 1 FROM tasks);
