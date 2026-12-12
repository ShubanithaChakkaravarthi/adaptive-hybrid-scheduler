#ifndef RESOURCE_MANAGER_H
#define RESOURCE_MANAGER_H

#include "task.h"

/* Initialize all resources */
void initialize_resources(
    Resource resources[],
    int resource_count
);

/* Acquire a mutex or semaphore */
int acquire_resource(
    Task *task,
    Resource resources[],
    int resource_count,
    int resource_id,
    int task_index
);

/* Release a previously acquired resource */
int release_resource(
    Task *task,
    Resource resources[],
    int resource_count,
    int resource_id,
    int task_index
);

/* Check whether a task can execute */
int is_task_blocked(Task *task);

/* Apply priority inheritance */
void apply_priority_inheritance(
    Task tasks[],
    int task_count,
    Resource resources[],
    int resource_count
);

/* Restore original task priorities */
void restore_priorities(
    Task tasks[],
    int task_count
);

/* Detect circular resource dependencies */
int detect_deadlock(
    Task tasks[],
    int task_count,
    Resource resources[],
    int resource_count
);

#endif