# THE LAST TRAIN
## Programming Fundamentals Project — Build & Run Guide

A command-based C++17 rescue and exploration simulation.

---



## 1. Build The Project

Open Command Prompt or PowerShell in the project root folder and run:

```bash
g++ -std=c++17 -Wall -Iinclude src/core/main_core.cpp src/core/level.cpp src/core/physics.cpp src/core/switches.cpp src/core/simulator.cpp src/core/viewer_iface_core.cpp src/core/logger.cpp src/core/util.cpp -o last_train
```
or
```bash
g++ -std=c++17 -Wall -Iinclude src/core/main_core.cpp src/core/level.cpp src/core/physics.cpp src/core/switches.cpp src/core/simulator.cpp src/core/viewer_iface_core.cpp src/core/logger.cpp src/core/util.cpp -o last_train.exe
```

If compilation succeeds, the compiler creates `last_train` or `last_train.exe` in the current folder.

### Run the program

In **Terminal**:

```
./last_train
```
or 

In **Terminal**:

```
./last_train.exe
```

## 2. Run the simulation

1. Start the program.
2. If it asks you to select a starting room, enter the floor and room numbers requested. Use a valid starting room.
3. Enter the commands below **one line at a time**, waiting for the program's response after each command.
4. At the end, check the game result and any output files written by your program.

---


## 3. Project files

A typical project layout is:

```text
The_Last_Train/
├── data/
│   ├── building.txt
│   └── initial-state.txt
├── include/
│   └── header files (.h)
├── src/
│   └── core/
│       └── source files (.cpp)
└── last_train.exe
```




---

