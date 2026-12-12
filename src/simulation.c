#include <stdio.h>
#include <string.h>

#include "simulation.h"
#include "resource_manager.h"


/* Return algorithm name */
static const char *get_algorithm_name(AlgorithmType algorithm)
{
    if (algorithm == ALGORITHM_EDF)
        return "EDF";

    if (algorithm == ALGORITHM_LLF)
        return "LLF";

    return "AHELF";
}


/* Write scheduling event to CSV */
static void log_schedule_event(
    FILE *file,
    int time,
    int task_id,
    int job_id,
    const char *event,
    int remaining_time,
    int resource_id,
    int priority)
{
    if (file == NULL)
        return;

    fprintf(file, "%d,%d,%d,%s,%d,%d,%d\n",
        time, task_id, job_id, event,
        remaining_time, resource_id, priority);
}


/* Export performance metrics to CSV */
static void export_metrics_csv(
    SimulationResults results,
    AlgorithmType algorithm)
{
    const char *filename = "results/metrics.csv";

    const char *mode =
        (algorithm == ALGORITHM_EDF) ? "w" : "a";

    FILE *file = fopen(filename, mode);

    if (file == NULL)
    {
        printf("Error: Could not create metrics.csv\n");
        return;
    }

    if (algorithm == ALGORITHM_EDF)
    {
        fprintf(file,
            "Algorithm,Completed Jobs,Unfinished Jobs,"
            "Average Response Time,Average Waiting Time,"
            "CPU Utilization,Context Switches,Mode Switches,"
            "Deadline Misses,Blocked Time,Deadlock\n");
    }

    fprintf(file,
        "%s,%d,%d,%.2f,%.2f,%.2f,%d,%d,%d,%d,%s\n",
        get_algorithm_name(algorithm),
        results.completed_jobs,
        results.unfinished_jobs,
        results.average_response_time,
        results.average_waiting_time,
        results.cpu_utilization,
        results.context_switches,
        results.mode_switches,
        results.deadline_misses,
        results.blocked_time_units,
        results.deadlock_detected ? "YES" : "NO");

    fclose(file);

    printf("Metrics exported: %s\n", filename);
}


/* Select a task according to the chosen algorithm */
static int select_task(
    Task tasks[],
    int count,
    int current_time,
    AlgorithmType algorithm,
    SchedulerState *state)
{
    if (algorithm == ALGORITHM_EDF)
        return select_edf_task(tasks, count, current_time);

    if (algorithm == ALGORITHM_LLF)
        return select_llf_task(tasks, count, current_time);

    return select_ahelf_task(
        tasks, count, current_time, state);
}


/* Apply priority inheritance and log priority changes */
static void apply_and_log_priority_inheritance(
    Task tasks[],
    int count,
    Resource resources[],
    int resource_count,
    int current_time,
    FILE *schedule_file)
{
    int old_priority[count > 0 ? count : 1];

    for (int i = 0; i < count; i++)
        old_priority[i] = tasks[i].effective_priority;

    apply_priority_inheritance(
        tasks, count, resources, resource_count);

    for (int i = 0; i < count; i++)
    {
        if (old_priority[i] != tasks[i].effective_priority)
        {
            printf("Time %2d: T%d priority changed: %d -> %d\n",
                current_time,
                tasks[i].task_id,
                old_priority[i],
                tasks[i].effective_priority);

            log_schedule_event(
                schedule_file,
                current_time,
                tasks[i].task_id,
                tasks[i].job_id,
                "PRIORITY_CHANGED",
                tasks[i].remaining_time,
                tasks[i].resource_id,
                tasks[i].effective_priority);
        }
    }
}


/* Run scheduling and resource simulation */
SimulationResults run_simulation(
    Task tasks[],
    int count,
    AlgorithmType algorithm,
    Resource resources[],
    int resource_count,
    int simulation_time)
{
    SimulationResults results = {0};

    SchedulerState state;
    state.current_mode = EDF_MODE;
    state.min_nlr = 0;

    initialize_resources(resources, resource_count);


    /* Create algorithm-specific schedule CSV */
    char filename[100];

    snprintf(filename, sizeof(filename),
        "results/schedule_%s.csv",
        get_algorithm_name(algorithm));

    FILE *schedule_file = fopen(filename, "w");

    if (schedule_file == NULL)
    {
        printf("Error: Could not create CSV file: %s\n", filename);
        printf("Check whether the results folder exists.\n");
    }
    else
    {
        fprintf(schedule_file,
            "time,task_id,job_id,event,remaining_time,resource_id,priority\n");
    }


    int current_time = 0;
    int total_execution = 0;
    int total_response = 0;
    int total_waiting = 0;
    int started_jobs = 0;

    int previous_task = -1;
    int previous_mode = state.current_mode;


    printf("\n====================================\n");

    if (algorithm == ALGORITHM_EDF)
        printf("EDF SCHEDULING\n");
    else if (algorithm == ALGORITHM_LLF)
        printf("LLF SCHEDULING\n");
    else
        printf("AHELF SCHEDULING\n");

    printf("====================================\n");


    /* Main simulation loop */
    while (current_time < simulation_time)
    {
        /* STEP 1: Apply priority inheritance */

        apply_and_log_priority_inheritance(
            tasks, count, resources, resource_count,
            current_time, schedule_file);


        /* STEP 2: Retry previously blocked tasks */

        int attempted[count > 0 ? count : 1];

        for (int i = 0; i < count; i++)
            attempted[i] = 0;

        for (int pass = 0; pass < count; pass++)
        {
            int selected_waiter = -1;

            for (int i = 0; i < count; i++)
            {
                if (!tasks[i].blocked ||
                    tasks[i].is_completed ||
                    tasks[i].release_time > current_time ||
                    attempted[i])
                    continue;

                if (selected_waiter == -1 ||
                    tasks[i].effective_priority >
                    tasks[selected_waiter].effective_priority)
                    selected_waiter = i;
            }

            if (selected_waiter == -1)
                break;

            attempted[selected_waiter] = 1;

            Task *waiting_task = &tasks[selected_waiter];

            if (acquire_resource(
                waiting_task, resources, resource_count,
                waiting_task->waiting_for_resource,
                selected_waiter))
            {
                waiting_task->resource_request_done = 1;
                waiting_task->resource_hold_remaining =
                    waiting_task->resource_hold_time;

                printf("Time %2d: T%d-J%d acquired Resource %d\n",
                    current_time, waiting_task->task_id,
                    waiting_task->job_id,
                    waiting_task->resource_id);

                log_schedule_event(
                    schedule_file, current_time,
                    waiting_task->task_id,
                    waiting_task->job_id,
                    "ACQUIRED",
                    waiting_task->remaining_time,
                    waiting_task->resource_id,
                    waiting_task->effective_priority);
            }
        }


        /* STEP 3: Apply priority inheritance again */

        apply_and_log_priority_inheritance(
            tasks, count, resources, resource_count,
            current_time, schedule_file);


        /* STEP 4: Detect deadlock */

        if (!results.deadlock_detected &&
            detect_deadlock(tasks, count, resources, resource_count))
        {
            results.deadlock_detected = 1;
        }


        /* STEP 5: Select a task */

        int selected = -1;

        for (int attempt = 0; attempt < count; attempt++)
        {
            selected = select_task(
                tasks, count, current_time,
                algorithm, &state);

            if (algorithm == ALGORITHM_AHELF &&
                state.current_mode != previous_mode)
            {
                results.mode_switches++;
                previous_mode = state.current_mode;
            }

            if (selected == -1)
                break;

            Task *candidate = &tasks[selected];

            if (!candidate->resource_request_done &&
                candidate->required_resource_id >= 0 &&
                candidate->execution_progress >=
                candidate->resource_request_time &&
                candidate->resource_hold_time > 0)
            {
                if (acquire_resource(
                    candidate, resources, resource_count,
                    candidate->required_resource_id, selected))
                {
                    candidate->resource_request_done = 1;
                    candidate->resource_hold_remaining =
                        candidate->resource_hold_time;

                    printf("Time %2d: T%d-J%d acquired Resource %d\n",
                        current_time, candidate->task_id,
                        candidate->job_id,
                        candidate->resource_id);

                    log_schedule_event(
                        schedule_file, current_time,
                        candidate->task_id,
                        candidate->job_id,
                        "ACQUIRED",
                        candidate->remaining_time,
                        candidate->resource_id,
                        candidate->effective_priority);
                }
                else
                {
                    printf("Time %2d: T%d-J%d BLOCKED waiting for Resource %d\n",
                        current_time, candidate->task_id,
                        candidate->job_id,
                        candidate->waiting_for_resource);

                    log_schedule_event(
                        schedule_file, current_time,
                        candidate->task_id,
                        candidate->job_id,
                        "BLOCKED",
                        candidate->remaining_time,
                        candidate->waiting_for_resource,
                        candidate->effective_priority);

                    apply_and_log_priority_inheritance(
                        tasks, count, resources, resource_count,
                        current_time, schedule_file);

                    selected = -1;
                    continue;
                }
            }
            else if (candidate->required_resource_id < 0)
            {
                candidate->resource_request_done = 1;
            }

            break;
        }


        /* STEP 6: Count blocked time */

        for (int i = 0; i < count; i++)
        {
            if (tasks[i].blocked &&
                !tasks[i].is_completed &&
                tasks[i].release_time <= current_time)
                results.blocked_time_units++;
        }


        /* STEP 7: Handle CPU idle time */

        if (selected == -1)
        {
            printf("Time %2d: CPU IDLE\n", current_time);

            log_schedule_event(
                schedule_file, current_time,
                0, 0, "IDLE", 0, -1, 0);

            previous_task = -1;
            current_time++;
            continue;
        }


        Task *task = &tasks[selected];


        /* STEP 8: Count context switches */

        if (previous_task != selected)
            results.context_switches++;

        previous_task = selected;


        /* STEP 9: Calculate response time */

        if (task->response_time == -1)
        {
            task->response_time =
                current_time - task->release_time;

            total_response += task->response_time;
            started_jobs++;
        }


        /* STEP 10: Execute one time unit */

        printf("Time %2d: Task T%d-J%d executing | Remaining: %d\n",
            current_time, task->task_id,
            task->job_id, task->remaining_time);

        log_schedule_event(
            schedule_file, current_time,
            task->task_id, task->job_id,
            "EXECUTING",
            task->remaining_time,
            task->resource_id,
            task->effective_priority);

        task->remaining_time--;
        task->execution_progress++;
        total_execution++;


        /* STEP 11: Update resource holding time */

        if (task->resource_acquired)
        {
            task->resource_hold_remaining--;

            if (task->resource_hold_remaining <= 0)
            {
                int released_resource = task->resource_id;

                printf("           T%d-J%d released Resource %d\n",
                    task->task_id, task->job_id,
                    released_resource);

                log_schedule_event(
                    schedule_file, current_time,
                    task->task_id, task->job_id,
                    "RELEASED",
                    task->remaining_time,
                    released_resource,
                    task->effective_priority);

                release_resource(
                    task, resources, resource_count,
                    released_resource, selected);
            }
        }


        /* STEP 12: Check job completion */

        if (task->remaining_time == 0)
        {
            task->is_completed = 1;
            task->completion_time = current_time + 1;

            if (task->resource_acquired)
            {
                int released_resource = task->resource_id;

                log_schedule_event(
                    schedule_file, current_time,
                    task->task_id, task->job_id,
                    "RELEASED", 0,
                    released_resource,
                    task->effective_priority);

                release_resource(
                    task, resources, resource_count,
                    released_resource, selected);
            }

            int waiting_time =
                task->completion_time -
                task->release_time -
                task->execution_time;

            if (waiting_time < 0)
                waiting_time = 0;

            total_waiting += waiting_time;
            results.completed_jobs++;

            if (task->completion_time > task->deadline)
            {
                task->deadline_missed = 1;
                results.deadline_misses++;
            }

            printf("           T%d-J%d COMPLETED | Waiting: %d\n",
                task->task_id, task->job_id, waiting_time);

            log_schedule_event(
                schedule_file, current_time,
                task->task_id, task->job_id,
                "COMPLETED", 0, -1,
                task->effective_priority);
        }

        current_time++;
    }


    /* STEP 13: Count unfinished jobs */

    for (int i = 0; i < count; i++)
    {
        if (!tasks[i].is_completed)
        {
            results.unfinished_jobs++;

            if (tasks[i].remaining_time > 0 &&
                tasks[i].deadline <= simulation_time &&
                !tasks[i].deadline_missed)
            {
                tasks[i].deadline_missed = 1;
                results.deadline_misses++;
            }
        }
    }


    /* STEP 14: Calculate performance metrics */

    if (started_jobs > 0)
        results.average_response_time =
            (double)total_response / started_jobs;

    if (results.completed_jobs > 0)
        results.average_waiting_time =
            (double)total_waiting / results.completed_jobs;

    results.cpu_utilization =
        ((double)total_execution / simulation_time) * 100.0;


    /* STEP 15: Export metrics */

    export_metrics_csv(results, algorithm);


    /* STEP 16: Display results */

    printf("\n---------- SIMULATION RESULTS ----------\n");

    printf("Completed Jobs       : %d\n", results.completed_jobs);
    printf("Unfinished Jobs      : %d\n", results.unfinished_jobs);
    printf("Average Response     : %.2f\n", results.average_response_time);
    printf("Average Waiting      : %.2f\n", results.average_waiting_time);
    printf("CPU Utilization      : %.2f%%\n", results.cpu_utilization);
    printf("Context Switches     : %d\n", results.context_switches);
    printf("Mode Switches        : %d\n", results.mode_switches);
    printf("Deadline Misses      : %d\n", results.deadline_misses);
    printf("Blocked Time Units   : %d\n", results.blocked_time_units);
    printf("Deadlock Detected    : %s\n",
        results.deadlock_detected ? "YES" : "NO");

    printf("----------------------------------------\n");


    /* Close schedule CSV */

    if (schedule_file != NULL)
    {
        fclose(schedule_file);
        printf("CSV generated: %s\n", filename);
    }

    return results;
}


/* Generate periodic jobs */
int generate_periodic_jobs(
    PeriodicTask periodic_tasks[],
    int periodic_count,
    int simulation_time,
    Task jobs[],
    int max_jobs)
{
    int job_count = 0;

    for (int i = 0; i < periodic_count; i++)
    {
        if (periodic_tasks[i].period <= 0)
            return job_count;

        if (periodic_tasks[i].execution_time <= 0 ||
            periodic_tasks[i].release_offset < 0)
            return job_count;

        int job_id = 1;

        for (int release = periodic_tasks[i].release_offset;
             release < simulation_time;
             release += periodic_tasks[i].period)
        {
            if (job_count >= max_jobs)
                return job_count;

            jobs[job_count].task_id = periodic_tasks[i].task_id;
            jobs[job_count].job_id = job_id++;
            jobs[job_count].release_time = release;

            jobs[job_count].execution_time =
                periodic_tasks[i].execution_time;

            jobs[job_count].remaining_time =
                periodic_tasks[i].execution_time;

            jobs[job_count].relative_deadline =
                periodic_tasks[i].relative_deadline;

            jobs[job_count].deadline =
                release + periodic_tasks[i].relative_deadline;

            jobs[job_count].completion_time = -1;
            jobs[job_count].response_time = -1;
            jobs[job_count].is_completed = 0;
            jobs[job_count].deadline_missed = 0;
            jobs[job_count].period = periodic_tasks[i].period;

            /* Resource configuration */

            jobs[job_count].required_resource_id =
                periodic_tasks[i].resource_id;

            jobs[job_count].resource_id = -1;

            jobs[job_count].resource_request_time =
                periodic_tasks[i].resource_request_time;

            jobs[job_count].resource_hold_time =
                periodic_tasks[i].resource_hold_time;

            jobs[job_count].resource_hold_remaining = 0;
            jobs[job_count].resource_acquired = 0;
            jobs[job_count].resource_request_done = 0;
            jobs[job_count].blocked = 0;
            jobs[job_count].waiting_for_resource = -1;

            /* Priority configuration */

            jobs[job_count].base_priority =
                periodic_tasks[i].priority;

            jobs[job_count].effective_priority =
                periodic_tasks[i].priority;

            jobs[job_count].execution_progress = 0;

            job_count++;
        }
    }

    return job_count;
}