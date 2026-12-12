#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "task.h"

typedef enum
{
    EDF_MODE,
    LLF_MODE
} SchedulerMode;

// Identifies which scheduling algorithm is being tested
typedef enum
{
    ALGORITHM_EDF,
    ALGORITHM_LLF,
    ALGORITHM_AHELF
} AlgorithmType;

typedef struct
{
    SchedulerMode current_mode;
    double min_nlr;
} SchedulerState;

int select_edf_task(Task tasks[], int count, int current_time);

int select_llf_task(Task tasks[], int count, int current_time);

int select_ahelf_task(
    Task tasks[],
    int count,
    int current_time,
    SchedulerState *state
);

#endif