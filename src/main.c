#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "simulation.h"
#include "resource_manager.h"

#define MAX_PERIODIC_TASKS 50
#define MAX_JOBS 2000
#define MAX_RESOURCES 10
#define CONFIG_FILE "input/simulation_config.csv"

static int read_config(
    int *simulation_time,
    PeriodicTask tasks[],
    int *task_count,
    Resource resources[],
    int *resource_count)
{
    FILE *file = fopen(CONFIG_FILE, "r");
    if (!file) {
        printf("Cannot open %s. Run the dashboard and save a configuration first.\n", CONFIG_FILE);
        return 0;
    }

    char line[256];
    int section = 0;
    *task_count = 0;
    *resource_count = 0;
    *simulation_time = 30;

    while (fgets(line, sizeof(line), file)) {
        char *p = line;
        while (isspace((unsigned char)*p)) p++;
        if (*p == '\0' || *p == '#') continue;

        if (strncmp(p, "SIMULATION,", 11) == 0) {
            if (sscanf(p, "SIMULATION,%d", simulation_time) != 1) {
                fclose(file); return 0;
            }
        } else if (strncmp(p, "TASKS", 5) == 0) {
            section = 1;
        } else if (strncmp(p, "RESOURCES", 9) == 0) {
            section = 2;
        } else if (section == 1) {
            PeriodicTask t;
            if (*task_count >= MAX_PERIODIC_TASKS ||
                sscanf(p, "%d,%d,%d,%d,%d,%d,%d,%d,%d",
                    &t.task_id, &t.execution_time, &t.period,
                    &t.relative_deadline, &t.resource_id,
                    &t.resource_request_time, &t.resource_hold_time,
                    &t.priority, &t.release_offset) != 9) {
                fclose(file); return 0;
            }
            tasks[(*task_count)++] = t;
        } else if (section == 2) {
            int id, type, capacity;
            if (*resource_count >= MAX_RESOURCES ||
                sscanf(p, "%d,%d,%d", &id, &type, &capacity) != 3) {
                fclose(file); return 0;
            }
            resources[*resource_count].resource_id = id;
            resources[*resource_count].type =
                (type == 0) ? RESOURCE_MUTEX : RESOURCE_SEMAPHORE;
            resources[*resource_count].capacity = capacity;
            resources[*resource_count].available = capacity;
            resources[*resource_count].owner_task_index = -1;
            resources[*resource_count].lock_count = 0;
            (*resource_count)++;
        }
    }
    fclose(file);

    if (*simulation_time < 1 || *simulation_time > 10000 ||
        *task_count < 1 || *resource_count < 1) return 0;

    for (int i = 0; i < *task_count; i++) {
        PeriodicTask *t = &tasks[i];
        if (t->task_id < 1 || t->execution_time < 1 ||
            t->period < 1 || t->relative_deadline < 1 ||
            t->priority < 0 || t->release_offset < 0 ||
            t->resource_request_time < 0 || t->resource_hold_time < 0)
            return 0;
        if (t->resource_id >= 0) {
            int found = 0;
            for (int r = 0; r < *resource_count; r++)
                if (resources[r].resource_id == t->resource_id) found = 1;
            if (!found) return 0;
        }
    }
    return 1;
}

int main(void)
{
    int simulation_time, periodic_count = 0, resource_count = 0;
    PeriodicTask periodic_tasks[MAX_PERIODIC_TASKS];
    Resource base_resources[MAX_RESOURCES];

    if (!read_config(&simulation_time, periodic_tasks, &periodic_count,
                     base_resources, &resource_count)) {
        printf("Invalid configuration. Check task/resource values in the dashboard.\n");
        return 1;
    }

    Task original_jobs[MAX_JOBS] = {0};
    int job_count = generate_periodic_jobs(periodic_tasks, periodic_count,
        simulation_time, original_jobs, MAX_JOBS);

    if (job_count < 1) {
        printf("No jobs generated. Increase simulation duration or check task periods.\n");
        return 1;
    }

    printf("\nADAPTIVE REAL-TIME TASK SCHEDULER\n");
    printf("Duration: %d | Periodic task definitions: %d | Generated jobs: %d\n",
        simulation_time, periodic_count, job_count);

    Task edf_jobs[MAX_JOBS], llf_jobs[MAX_JOBS], ahelf_jobs[MAX_JOBS];
    memcpy(edf_jobs, original_jobs, sizeof(Task) * job_count);
    memcpy(llf_jobs, original_jobs, sizeof(Task) * job_count);
    memcpy(ahelf_jobs, original_jobs, sizeof(Task) * job_count);

    Resource edf_resources[MAX_RESOURCES], llf_resources[MAX_RESOURCES],
             ahelf_resources[MAX_RESOURCES];
    memcpy(edf_resources, base_resources, sizeof(Resource) * resource_count);
    memcpy(llf_resources, base_resources, sizeof(Resource) * resource_count);
    memcpy(ahelf_resources, base_resources, sizeof(Resource) * resource_count);

    run_simulation(edf_jobs, job_count, ALGORITHM_EDF, edf_resources,
                   resource_count, simulation_time);
    run_simulation(llf_jobs, job_count, ALGORITHM_LLF, llf_resources,
                   resource_count, simulation_time);
    run_simulation(ahelf_jobs, job_count, ALGORITHM_AHELF, ahelf_resources,
                   resource_count, simulation_time);

    printf("\nAll three algorithms completed. Dashboard results are in results/.\n");
    return 0;
}
