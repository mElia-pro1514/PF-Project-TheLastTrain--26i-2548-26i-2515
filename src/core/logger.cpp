#include "logger.h"
#include "util.h"
#include <fstream>
#include <cstdlib>
using namespace std;

// File persistence for savegame.txt and game_summary.txt using primitive variables
static const char* OBJECTIVE_NAMES[NUM_OBJECTIVES] = {
    "Master Key collected",
    "Clue Digit 4 found",
    "Clue Digit 2 found",
    "Clue Digit 7 found",
    "Cabinet unlocked",
    "Train Key collected",
    "Fuse collected",
    "Fuse installed",
    "Lift Pass acquired",
    "Lift 2 active",
    "Passenger rescued",
    "Cat Carrier collected",
    "Cat secured",
    "Train prepared",
    "Mission won",
    "Mission failed"
};
static bool splitLine(const char* line, char* key, char* value) {
    int colon = -1;
    for (int i = 0; line[i] != '\0'; i++) {
        if (line[i] == ':') {
            colon = i;
            break;
        }
    }
    if (colon == -1) return false;
    for (int i = 0; i < colon; i++) {
        key[i] = line[i];
    }
    key[colon] = '\0';
    int v = 0;
    while (line[colon + 1 + v] != '\0') {
        value[v] = line[colon + 1 + v];
        v++;
    }
    value[v] = '\0';
    trimWhitespace(key);
    trimWhitespace(value);
    return true;
}
static bool isRoomKey(const char* key, int& floorNo, int& roomNo) {
    if (key[0] != 'R' || key[1] != 'O' || key[2] != 'O' || key[3] != 'M') return false;
    if (key[4] != '_' || key[5] != 'F') return false;
    if (key[7] != '_' || key[8] != 'R' || key[10] != '\0') return false;
    floorNo = key[6] - '0';
    roomNo = key[9] - '0';
    if (floorNo < 1 || floorNo > NUM_FLOORS) return false;
    if (roomNo < 1 || roomNo > ROOMS_PER_FLOOR) return false;
    return true;
}
static void resetLoadedState(int& playerFloor, int& playerRoom,int& energy, int& time, int& score,
char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    playerFloor = 0;
    playerRoom = 0;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    emergencyTripsLeft = 0;
    inventoryCount = 0;
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) {
        inventory[i] = ' ';
    }
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        objectives[i] = false;
    }
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entityCounts[f][r] = 0;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) {
                roomEntities[f][r][e] = ENT_NONE;
            }
        }
    }
}
bool saveGameStateToFile(const char* filename, int playerFloor, int playerRoom,int energy, int time, int score, const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    ofstream file(filename);
    if (!file) return false;
    file << "PLAYER_FLOOR: " << playerFloor << endl;
    file << "PLAYER_ROOM: " << playerRoom << endl;
    file << "ENERGY: " << energy << endl;
    file << "TIME: " << time << endl;
    file << "SCORE: " << score << endl;
    file << "EMERGENCY_TRIPS: " << emergencyTripsLeft << endl;
    file << "INVENTORY: ";
    if (inventoryCount == 0) {
        file << "NONE";
    }
    for (int i = 0; i < inventoryCount; i++) {
        file << inventory[i];
    }
    file << endl;
    file << "OBJECTIVES: ";
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        file << (objectives[i] ? '1' : '0');
    }
    file << endl;
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            file << "ROOM_F" << (f + 1) << "_R" << (r + 1) << ": ";
            if (entityCounts[f][r] == 0) {
                file << "NONE";
            }
            for (int e = 0; e < entityCounts[f][r]; e++) {
                file << roomEntities[f][r][e];
            }
            file << endl;
        }
    }
    bool ok = !file.fail();
    file.close();
    return ok;
}
bool loadGameStateFromFile(const char* filename, int& playerFloor, int& playerRoom,int& energy, int& time, int& score,
char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
 bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    ifstream file(filename);
    if (!file) return false;
    resetLoadedState(playerFloor, playerRoom, energy, time, score,
    inventory, inventoryCount, objectives, emergencyTripsLeft,
    roomEntities, entityCounts);
    char line[MAX_LINE_LEN];
    char key[MAX_LINE_LEN];
    char value[MAX_LINE_LEN];
    while (file.getline(line, MAX_LINE_LEN)) {
        if (!splitLine(line, key, value)) continue;
        int f = 0;
        int r = 0;
        if (stringEquals(key, "PLAYER_FLOOR")) {
            playerFloor = atoi(value);
        }
        else if (stringEquals(key, "PLAYER_ROOM")) {
            playerRoom = atoi(value);
        }
        else if (stringEquals(key, "ENERGY")) {
            energy = clampInt(atoi(value), 0, MAX_ENERGY);
        }
        else if (stringEquals(key, "TIME")) {
            time = clampInt(atoi(value), 0, MAX_TIME);
        }
        else if (stringEquals(key, "SCORE")) {
            score = atoi(value);
        }
        else if (stringEquals(key, "EMERGENCY_TRIPS")) {
            emergencyTripsLeft = atoi(value);
        }
        else if (stringEquals(key, "INVENTORY")) {
            if (!stringEquals(value, "NONE")) {
                for (int i = 0; value[i] != '\0' && inventoryCount < MAX_INVENTORY_CAPACITY; i++) {
                    inventory[inventoryCount] = value[i];
                    inventoryCount++;
                }
            }
        }
        else if (stringEquals(key, "OBJECTIVES")) {
            for (int i = 0; i < NUM_OBJECTIVES && value[i] != '\0'; i++) {
                objectives[i] = (value[i] == '1');
            }
        }
        else if (isRoomKey(key, f, r)) {
            if (!stringEquals(value, "NONE")) {
                for (int i = 0; value[i] != '\0' && i < MAX_ENTITIES_PER_ROOM; i++) {
                    roomEntities[f - 1][r - 1][i] = value[i];
                    entityCounts[f - 1][r - 1] = i + 1;
                }
            }
        }
    }
    file.close();
    if (playerFloor < 1 || playerFloor > NUM_FLOORS) return false;
    if (playerRoom < 1 || playerRoom > ROOMS_PER_FLOOR) return false;
    return true;
}
void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory) {
    ofstream file(filename);
    if (!file) return;
    file << "===== THE LAST TRAIN: GAME SUMMARY =====" << endl;
    file << "Result           : " << (victory ? "VICTORY" : "DEFEAT") << endl;
    file << "Final Score      : " << score << endl;
    file << "Remaining Energy : " << remainingEnergy << " / " << MAX_ENERGY << endl;
    file << "Remaining Time   : " << remainingTime << " / " << MAX_TIME << endl;
    file << endl;
    file << "Objectives Checklist:" << endl;
    int completed = 0;
    for (int i = 0; i <= OBJ_TRAIN_PREPARED; i++) {
        if (objectives[i]) {
            file << "[X] ";
            completed++;
        } else {
            file << "[ ] ";
        }
        file << OBJECTIVE_NAMES[i] << endl;
    }
    file << endl;
    file << "Session Audit:" << endl;
    file << "Objectives completed: " << completed << " / " << (OBJ_TRAIN_PREPARED + 1) << endl;
    if (victory) {
        file << "Outcome: Mission completed successfully." << endl;
    } else if (remainingEnergy == 0) {
        file << "Outcome: Mission failed, Energy exhausted." << endl;
    } else if (remainingTime == 0) {
        file << "Outcome: Mission failed, Time ran out." << endl;
    } else {
        file << "Outcome: Session ended before the mission was completed." << endl;
    }
    file.close();
}