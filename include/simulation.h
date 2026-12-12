#ifndef SIMULATION_H
#define SIMULATION_H

#include "task.h"
#include "scheduler.h"


typedef struct
{
    double average_response_time;
    double average_waiting_time;
    double cpu_utilization;

    int context_switches;
    int mode_switches;
    int deadline_misses;

    int completed_jobs;
    int unfinished_jobs;

    int blocked_time_units;
    int deadlock_detected;

} SimulationResults;


/* Run scheduling and resource simulation */
SimulationResults run_simulation(
    Task tasks[],
    int count,
    AlgorithmType algorithm,
    Resource resources[],
    int resource_count,
    int simulation_time
);


/* Generate jobs from periodic task definitions */
int generate_periodic_jobs(
    PeriodicTask periodic_tasks[],
    int periodic_count,
    int simulation_time,
    Task jobs[],
    int max_jobs
);

#endif