#ifndef TASK_H
#define TASK_H

#define MAX_RESOURCES 10

typedef struct
{
    int task_id;
    int job_id;

    int release_time;
    int execution_time;
    int remaining_time;

    int deadline;
    int completion_time;
    int response_time;

    int is_completed;
    int deadline_missed;

    int period;
    int relative_deadline;

    /* Resource management */
    int required_resource_id;
    int resource_id;
    int resource_request_time;
    int resource_hold_time;
    int resource_hold_remaining;

    int resource_acquired;
    int resource_request_done;
    int blocked;
    int waiting_for_resource;

    /* Priority management */
    int base_priority;
    int effective_priority;

    int execution_progress;

} Task;


typedef struct
{
    int task_id;
    int execution_time;
    int period;
    int relative_deadline;

    /* Resource configuration */
    int resource_id;
    int resource_request_time;
    int resource_hold_time;
    int priority;

    /* Initial release offset */
    int release_offset;

} PeriodicTask;


typedef enum
{
    RESOURCE_MUTEX,
    RESOURCE_SEMAPHORE
} ResourceType;


typedef struct
{
    int resource_id;
    ResourceType type;

    int capacity;
    int available;

    int owner_task_index;

    int lock_count;

} Resource;

#endif