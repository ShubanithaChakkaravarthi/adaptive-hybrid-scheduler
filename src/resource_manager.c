#include <stdio.h>
#include "resource_manager.h"

/* Find resource using its ID */
static int find_resource(
    Resource resources[],
    int resource_count,
    int resource_id)
{
    for (int i = 0; i < resource_count; i++)
    {
        if (resources[i].resource_id == resource_id)
            return i;
    }

    return -1;
}


/* Initialize resources */
void initialize_resources(
    Resource resources[],
    int resource_count)
{
    for (int i = 0; i < resource_count; i++)
    {
        if (resources[i].type == RESOURCE_MUTEX)
            resources[i].capacity = 1;

        if (resources[i].capacity < 1)
            resources[i].capacity = 1;

        resources[i].available = resources[i].capacity;
        resources[i].owner_task_index = -1;
        resources[i].lock_count = 0;
    }
}


/* Acquire a resource */
int acquire_resource(
    Task *task,
    Resource resources[],
    int resource_count,
    int resource_id,
    int task_index)
{
    int index = find_resource(
        resources,
        resource_count,
        resource_id
    );

    if (index == -1)
        return 0;

    Resource *resource = &resources[index];

    /* Already holding this resource */
    if (task->resource_acquired &&
        task->resource_id == resource_id)
        return 1;

    /* A task can hold only one resource */
    if (task->resource_acquired)
        return 0;

    if (resource->available > 0)
    {
        if (resource->type == RESOURCE_MUTEX)
        {
            resource->owner_task_index = task_index;
        }

        resource->available--;
        resource->lock_count++;

        task->resource_id = resource_id;
        task->resource_acquired = 1;
        task->blocked = 0;
        task->waiting_for_resource = -1;

        return 1;
    }

    /* Resource unavailable */
    task->blocked = 1;
    task->waiting_for_resource = resource_id;

    return 0;
}


/* Release a resource */
int release_resource(
    Task *task,
    Resource resources[],
    int resource_count,
    int resource_id,
    int task_index)
{
    int index = find_resource(
        resources,
        resource_count,
        resource_id
    );

    if (index == -1)
        return 0;

    Resource *resource = &resources[index];

    if (!task->resource_acquired ||
        task->resource_id != resource_id)
        return 0;

    if (resource->type == RESOURCE_MUTEX)
    {
        if (resource->owner_task_index != task_index)
            return 0;

        resource->owner_task_index = -1;
    }

    resource->available++;

    if (resource->available > resource->capacity)
        resource->available = resource->capacity;

    if (resource->lock_count > 0)
        resource->lock_count--;

    /* Clear currently held resource */
    task->resource_id = -1;
    task->resource_acquired = 0;
    task->resource_hold_remaining = 0;

    /* Keep required_resource_id unchanged */
    return 1;
}


/* Check whether task is blocked */
int is_task_blocked(Task *task)
{
    return task->blocked;
}


/* Apply priority inheritance */
void apply_priority_inheritance(
    Task tasks[],
    int task_count,
    Resource resources[],
    int resource_count)
{
    /* Restore base priorities */
    for (int i = 0; i < task_count; i++)
    {
        tasks[i].effective_priority =
            tasks[i].base_priority;
    }

    /* Propagate priority to mutex owners */
    for (int pass = 0; pass < task_count; pass++)
    {
        for (int i = 0; i < task_count; i++)
        {
            if (!tasks[i].blocked)
                continue;

            int resource_index = find_resource(
                resources,
                resource_count,
                tasks[i].waiting_for_resource
            );

            if (resource_index == -1)
                continue;

            Resource *resource = &resources[resource_index];

            if (resource->type != RESOURCE_MUTEX)
                continue;

            int owner = resource->owner_task_index;

            if (owner >= 0 && owner < task_count)
            {
                if (tasks[i].effective_priority >
                    tasks[owner].effective_priority)
                {
                    tasks[owner].effective_priority =
                        tasks[i].effective_priority;
                }
            }
        }
    }
}


/* Restore original priorities */
void restore_priorities(
    Task tasks[],
    int task_count)
{
    for (int i = 0; i < task_count; i++)
    {
        tasks[i].effective_priority =
            tasks[i].base_priority;
    }
}


/* Deadlock detection using wait-for graph */
static int dfs_deadlock(
    int node,
    Task tasks[],
    int task_count,
    Resource resources[],
    int resource_count,
    int visited[],
    int recursion_stack[])
{
    visited[node] = 1;
    recursion_stack[node] = 1;

    if (tasks[node].blocked)
    {
        int index = find_resource(
            resources,
            resource_count,
            tasks[node].waiting_for_resource
        );

        if (index != -1 &&
            resources[index].type == RESOURCE_MUTEX)
        {
            int owner = resources[index].owner_task_index;

            if (owner >= 0 && owner < task_count)
            {
                if (!visited[owner])
                {
                    if (dfs_deadlock(
                        owner,
                        tasks,
                        task_count,
                        resources,
                        resource_count,
                        visited,
                        recursion_stack))
                        return 1;
                }
                else if (recursion_stack[owner])
                {
                    return 1;
                }
            }
        }
    }

    recursion_stack[node] = 0;
    return 0;
}


int detect_deadlock(
    Task tasks[],
    int task_count,
    Resource resources[],
    int resource_count)
{
    if (task_count <= 0)
        return 0;

    int visited[task_count];
    int recursion_stack[task_count];

    for (int i = 0; i < task_count; i++)
    {
        visited[i] = 0;
        recursion_stack[i] = 0;
    }

    for (int i = 0; i < task_count; i++)
    {
        if (!visited[i])
        {
            if (dfs_deadlock(
                i,
                tasks,
                task_count,
                resources,
                resource_count,
                visited,
                recursion_stack))
            {
                printf("\nDEADLOCK DETECTED!\n");
                return 1;
            }
        }
    }

    return 0;
}