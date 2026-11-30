<div align="center">
  <h1>🎲</h1>
  <h1>THE LAST TRAIN</h1>
  <p>
    A Command-Based C++17 Rescue &amp; Exploration Simulation
    <br />
    Navigate a multi-floor building, manage limited energy and time, solve security puzzles, and complete rescue objectives before the last train departs.
  </p>

  
</div>





<div align="center">
<h2>Contributors</h2>

This project exists thanks to all the people who contribute. [[Contribute](https://github.com/mElia-pro1514/PF-Project-TheLastTrain--26i-2548-26i-2515/graphs/contributors)].


<table align="center">
  <tr>
    <td align="center">
      <a href="https://github.com/mElia-pro1514">
        <img src="https://github.com/mElia-pro1514.png" width="64" height="64" alt="mElia-pro1514" />
      </a>
      <br />
    </td>
    <td align="center">
    <a href="https://github.com/i262515-ammar">
      <img src="https://github.com/i262515-ammar.png" width="64" height="64" alt="i262515-ammar" /></b>
    </a>
    <br />
   </td>
 </tr>
</table>
</div>

---

## Gameplay Preview

<div align="center">
  <img src="docs/ConsoleUI.png" alt="The Last Train Terminal Gameplay" width="750"  />
</div>

---

## ✨ Overview

**The Last Train** is a terminal-based strategy and resource-management simulation written in C++17. Players explore a 5-floor, 20-room facility (`F1-R1` to `F5-R4`) rendered dynamically in ASCII. Every action consumes **Energy** and **Time**—requiring careful planning across staircases, elevators, locked doors, and hidden security panels to rescue passengers and evacuate before time runs out.

###  Key Features
* **Dynamic ASCII Building Map:** Real-time terminal rendering displaying player position (`P`), room connections, interactive objects, energy, time, score, and inventory.
* **Multi-Floor Navigation:** Traverse rooms via ordinary doors (`D`), windows (`W`), staircases (`S1`–`S3`), and lifts (`L1` for Floors 1–2, `L2` for Floors 2, 4, and 5).
* **Resource & Survival Mechanics:** Balance **Energy** and **Time** on every move while collecting items like Energy Packs, Med Kits, Time Tokens, and Toolkits.
* **Security & Puzzle System:** Unlock restricted doors using the Master Key (`<`), collect clue digits (`427`) to crack security panels (`;`), and use Lift Passes (`(`) or Access Cards (`$`).
* **Save & Load Persistence:** Serialize and restore full game states mid-run, plus automatic generation of a final `game_summary.txt` report.

---

### Game Legend & Commands

### Map Symbols & Objects

| Symbol | Meaning | Symbol | Item / Object |
| :---: | :--- | :---: | :--- |
| `D` | Ordinary Door | `<` | Master Key |
| `W` | Window | `)` | Energy Pack |
| `#` | Solid Wall (Impassable) | `\` | Toolkit |
| `L` | Locked Door (Requires Master Key) | `*` | Fuse |
| `S1`–`S3` | Staircases (`F1↔F2`, `F2↔F3`, `F4↔F5`) | `@` | Cat Carrier |
| `L1` / `L2` | Lift 1 (`F1–F2`) / Lift 2 (`F2, F4, F5`) | `$` | Access Card |
| `%` | Med Kit | `~` | Cat |
| `!` | Passenger | `&` | Time Token |
| `;` | Control Panel | `(` | Lift Pass |
| `^` | Cabinet | `0-9` | Clue Digits |

### Available Commands

| Command | Description |
| :--- | :--- |
| `move <F> <R>` | Move to an adjacent connected floor `<F>` and room `<R>` (e.g., `move 5 2`) |
| `inspect` | Inspect the current room for hidden items, clues, or details |
| `collect <sym>` | Pick up an item in the current room using its symbol (e.g., `collect $`) |
| `use <sym>` | Use an item from your inventory (e.g., Energy Pack, Med Kit, Key) |
| `unlock <code>` | Enter a discovered numeric code to unlock security panels |
| `board` | Board the rescue transport / elevator when evacuation conditions are met |
| `save` | Save the current game state to file |
| `help` | Display in-game command instructions |
| `quit` | Exit the simulation |

---

## 🛠️ Getting Started

### Prerequisites
* A C++17 compatible compiler (`g++`, `clang++`, or MSVC)
* Terminal / Command Prompt / PowerShell
##
### Build Instructions
```bash
# frist command
g++ -std=c++17 -Wall -Iinclude src/core/main_core.cpp src/core/level.cpp src/core/physics.cpp src/core/switches.cpp src/core/simulator.cpp src/core/viewer_iface_core.cpp src/core/logger.cpp src/core/util.cpp -o last_train

```
   or

```bash
# second command
g++ -std=c++17 -Wall -Iinclude src/core/main_core.cpp src/core/level.cpp src/core/physics.cpp src/core/switches.cpp src/core/simulator.cpp src/core/viewer_iface_core.cpp src/core/logger.cpp src/core/util.cpp -o last_train.exe
```
##
### Run the Simulation
```bash
# for frist command
./last_train

# for second command
./last_train.exe
```
1. Enter a valid starting floor and room number if prompted (or load an existing save).
2. Enter commands **one line at a time** and monitor your energy, time, and objective progress.
3. Check the generated summary file upon mission completion or defeat.

---

## 📂 Project Structure

```bash
The_Last_Train/
|
├── data/
│   ├── building.txt            
│   └── initial-state.txt       # Starting energy, time, score, 
|
├── docs/                     # Screenshots & architecture diagrams 
│   ├──  ConsoleUI.png
│   ├──  Flowchart.png
│   └──  Project_Diagram.png
|
├── include/                    # Modular C++ header files (.h)
│    ├── config.h    
│    ├── level.h        
│    ├── logger.h        
│    ├── physics.h      
│    ├── simulator.h      
│    ├── switches.h     
│    ├── viewer_iface.h
│    └── util.h
|
├── src/
│   └── core/
│       ├── main_core.cpp       
│       ├── level.cpp          
│       ├── physics.cpp        
│       ├── switches.cpp       
│       ├── simulator.cpp      
│       ├── viewer_iface_core.cpp 
│       ├── logger.cpp          
│       └── util.cpp           
|
├── out/
|    ├── savegame.txt 
|    └── game_summary.txt
|
├── README.md
├── LICENSE
├── CMakeLists.txt
└── last_train.exe
       
```

---

## ⛩️ System Architecture & Logic Flow

<details>
<summary>Click to view System Architecture &amp; Game Logic Diagrams</summary>
<br />

### Modular Architecture
<img src="docs/Project_Diagram.png" alt="System Architecture Diagram" width="100%" />

### Complete Game Logic Flowchart
<img src="docs/Flowchart.png" alt="System Architecture Diagram" width="100%" />

</details>

---

## 📄 License

Distributed under the **MIT License**. See [`LICENSE`](LICENSE) for more information.


