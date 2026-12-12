#include "scheduler.h"

/* Earliest Deadline First */
int select_edf_task(
    Task tasks[],
    int count,
    int current_time)
{
    int selected = -1;

    for (int i = 0; i < count; i++)
    {
        if (tasks[i].release_time <= current_time &&
            tasks[i].remaining_time > 0 &&
            !tasks[i].is_completed &&
            !tasks[i].blocked)
        {
            if (selected == -1 ||
                tasks[i].deadline < tasks[selected].deadline ||
                (tasks[i].deadline == tasks[selected].deadline &&
                 tasks[i].effective_priority >
                 tasks[selected].effective_priority))
            {
                selected = i;
            }
        }
    }

    return selected;
}


/* Least Laxity First */
int select_llf_task(
    Task tasks[],
    int count,
    int current_time)
{
    int selected = -1;
    int minimum_laxity = 0;

    for (int i = 0; i < count; i++)
    {
        if (tasks[i].release_time <= current_time &&
            tasks[i].remaining_time > 0 &&
            !tasks[i].is_completed &&
            !tasks[i].blocked)
        {
            int laxity = tasks[i].deadline -
                         current_time -
                         tasks[i].remaining_time;

            if (selected == -1 ||
                laxity < minimum_laxity ||
                (laxity == minimum_laxity &&
                 tasks[i].effective_priority >
                 tasks[selected].effective_priority))
            {
                minimum_laxity = laxity;
                selected = i;
            }
        }
    }

    return selected;
}


/* Adaptive Hybrid EDF-LLF */
int select_ahelf_task(
    Task tasks[],
    int count,
    int current_time,
    SchedulerState *state)
{
    double min_nlr = 999999.0;
    int ready_found = 0;

    for (int i = 0; i < count; i++)
    {
        if (tasks[i].release_time <= current_time &&
            tasks[i].remaining_time > 0 &&
            !tasks[i].is_completed &&
            !tasks[i].blocked)
        {
            int laxity = tasks[i].deadline -
                         current_time -
                         tasks[i].remaining_time;

            double nlr = (double)laxity /
                         tasks[i].remaining_time;

            if (!ready_found || nlr < min_nlr)
                min_nlr = nlr;

            ready_found = 1;
        }
    }

    if (!ready_found)
    {
        state->min_nlr = 0;
        return -1;
    }

    state->min_nlr = min_nlr;

    /* Hysteresis-based switching */
    if (state->current_mode == EDF_MODE && min_nlr <= 0.5)
    {
        state->current_mode = LLF_MODE;
    }
    else if (state->current_mode == LLF_MODE && min_nlr >= 0.7)
    {
        state->current_mode = EDF_MODE;
    }

    if (state->current_mode == EDF_MODE)
        return select_edf_task(tasks, count, current_time);

    return select_llf_task(tasks, count, current_time);
}