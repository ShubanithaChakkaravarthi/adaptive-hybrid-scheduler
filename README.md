# Adaptive Hybrid EDF-LLF Real-Time Scheduler

A simulator for real-time task scheduling and shared-resource management. It implements and compares three approaches on a single CPU core:

- **EDF** (Earliest Deadline First): runs the ready task with the earliest absolute deadline.
- **LLF** (Least Laxity First): runs the ready task with the least remaining laxity.
- **AHELF** (Adaptive Hybrid EDF-LLF): switches between EDF and LLF based on laxity conditions.

The scheduling engine is written in C. A Python (Tkinter) dashboard visualizes schedules and performance.

## Features

- Periodic real-time task simulation on a single core
- Mutex and semaphore resource synchronization
- Priority inversion and priority inheritance simulation
- Performance metrics: CPU utilization, response time, ready-queue waiting time, deadline misses, context switches, and adaptive mode switches
- Saved results for comparing algorithms under different workloads

## Project Structure

## Getting Started

### Requirements
- GCC (Linux, WSL, or MinGW on Windows)
- Python 3.8+ with Matplotlib for the dashboard

### Build and run the simulator
```bash
gcc src/*.c -Iinclude -o scheduler -lm
./scheduler
```

### Run the dashboard
```bash
pip install matplotlib
python gui/dashboard.py
```

### Browser simulator
Open `web/index.html` in any modern browser.

## Results

Results from the experiments are stored in `results/`:
- `metrics.csv`: summary metrics per algorithm
- `schedule_EDF.csv`, `schedule_LLF.csv`, `schedule_AHELF.csv`: task execution timelines
- `initial_algorithm_comparison.txt`, `workload_4_preemption.txt`: comparison notes

## Limitations

- This is a simulation. A general-purpose OS like Linux does not guarantee hard real-time behavior.
- Results depend on the workloads defined in the simulator.

## Author

**Shubanitha Chakkaravarthi**: Electronics and Communication Engineering student
[GitHub](https://github.com/ShubanithaChakkaravarthi) · [LinkedIn](https://linkedin.com/in/shubanitha-chakkaravarthi-46540b338)
