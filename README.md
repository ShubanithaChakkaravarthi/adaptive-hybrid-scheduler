ADAPTIVE REAL-TIME TASK SCHEDULER AND RESOURCE MANAGEMENT SIMULATOR

Project Overview

This project develops a software-based simulator for real-time task scheduling and resource management. It implements and compares three scheduling approaches: Earliest Deadline First (EDF), Least Laxity First (LLF), and a proposed Adaptive Hybrid EDF–LLF (AHELF) algorithm.

The simulator demonstrates how real-time tasks are scheduled, how shared resources are managed, and how scheduling performance changes under different workloads.

Objectives

- Implement EDF and LLF scheduling algorithms.
- Develop the proposed AHELF adaptive scheduling algorithm.
- Simulate periodic real-time tasks on a single CPU core.
- Demonstrate resource synchronization using mutexes and semaphores.
- Simulate priority inversion and priority inheritance.
- Compare scheduling performance using measurable metrics.

Technologies Used

- C: Scheduling and resource-management engine
- Python: Graphical user interface
- Tkinter: GUI development
- Matplotlib: Scheduling visualizations and performance graphs
- GCC: C compiler
- Visual Studio Code: Development environment

Scheduling Algorithms

1. EDF – Earliest Deadline First: Selects the ready task with the earliest absolute deadline.
2. LLF – Least Laxity First: Selects the ready task with the least remaining laxity.
3. AHELF – Adaptive Hybrid EDF–LLF: Dynamically switches between EDF and LLF based on task laxity conditions.

Performance Metrics

- CPU utilization
- Average response time
- Ready-queue waiting time
- Deadline misses
- Context switches
- Adaptive mode switches

Project Status

Development in progress.