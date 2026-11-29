#include "logger.h"
#include "util.h"
#include <fstream>
#include <cstdio>
#include <cstring>
#include <new>
using namespace std;

// File persistence for savegame.txt and game_summary.txt using primitive variables
static char** actionLog = nullptr;
static int actionLogCount = 0;
static int actionLogCapacity = 0;

static const char* OBJECTIVE_NAMES[OBJ_MISSION_WON] = {
    "Master Key collected",
    "Clue Digit 4 found",
    "Clue Digit 2 found",
    "Clue Digit 7 found",
    "Cabinet unlocked",
    "Train Key acquired",
    "Fuse collected",
    "Fuse installed",
    "Lift Pass collected",
    "Lift 2 active",
    "Passenger rescued",
    "Cat Carrier collected",
    "Cat secured",
    "Train prepared and boarded"
};

static const char* OBJECTIVE_SAVE_KEYS[NUM_OBJECTIVES] = {
    "MASTER_KEY_COLLECTED",
    "CLUE_DIGIT_4_FOUND",
    "CLUE_DIGIT_2_FOUND",
    "CLUE_DIGIT_7_FOUND",
    "CABINET_UNLOCKED",
    "TRAIN_KEY_ACQUIRED",
    "FUSE_COLLECTED",
    "FUSE_INSTALLED",
    "LIFT_PASS_COLLECTED",
    "LIFT_2_ACTIVE",
    "PASSENGER_RESCUED",
    "CAT_CARRIER_COLLECTED",
    "CAT_SECURED",
    "TRAIN_PREPARED_AND_BOARDED",
    "MISSION_VICTORY",
    "MISSION_FAILURE"
};

void logAction(const char* command, bool accepted,int playerFloor, int playerRoom,int energy, int time, int score){
    if (command == nullptr){
        return;
    }
    char line[MAX_LINE_LEN];
    snprintf(line, MAX_LINE_LEN, "%s | %s | F%d-R%d | Energy: %d | Time: %d | Score: %d",command, accepted ? "OK" : "REJECTED",playerFloor, playerRoom, energy, time, score);

    if(actionLogCount==actionLogCapacity){
        int newCapacity = actionLogCapacity == 0 ? 8 : actionLogCapacity * 2;
        char** newLog = new (nothrow) char*[newCapacity];
        if (newLog == nullptr) return;
        for (int i = 0; i < actionLogCount; i++) newLog[i] = actionLog[i];
        delete[] actionLog;
        actionLog = newLog;
        actionLogCapacity = newCapacity;
    }

    int length = (int)strlen(line);
    char* savedLine = new (nothrow) char[length + 1];
    if (savedLine == nullptr) return;
    memcpy(savedLine, line, length + 1);
    actionLog[actionLogCount++] = savedLine;
}

void freeActionLog(){
    for (int i = 0; i < actionLogCount; i++) delete[] actionLog[i];
    delete[] actionLog;
    actionLog = nullptr;
    actionLogCount = 0;
    actionLogCapacity = 0;
}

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
    int length = 0;
    while (key[length] != '\0' && length < MAX_LINE_LEN) length++;
    if (length != 10) return false;
    if (key[0] != 'R' || key[1] != 'O' || key[2] != 'O' || key[3] != 'M') return false;
    if (key[4] != '_' || key[5] != 'F') return false;
    if (key[7] != '_' || key[8] != 'R' || key[10] != '\0') return false;
    if (key[6] < '1' || key[6] > '5' || key[9] < '1' || key[9] > '4') return false;
    floorNo = key[6] - '0';
    roomNo = key[9] - '0';
    if (floorNo < 1 || floorNo > NUM_FLOORS) return false;
    if (roomNo < 1 || roomNo > ROOMS_PER_FLOOR) return false;
    return true;
}

static bool isKnownSymbol(char symbol){
    return symbol == ENT_MASTER_KEY || symbol == ENT_ENERGY_PACK ||
           symbol == ENT_EMERGENCY_TOOLKIT || symbol == ENT_CLUE_4 ||
           symbol == ENT_FUSE || symbol == ENT_CAT || symbol == ENT_CONTROL_PANEL ||
           symbol == ENT_LIFT_PASS || symbol == ENT_PASSENGER ||
           symbol == ENT_MEDICAL_KIT || symbol == ENT_EMERGENCY_CARD ||
           symbol == ENT_CLUE_2 || symbol == ENT_CLUE_7 ||
           symbol == ENT_CABINET_TRAIN_KEY || symbol == ENT_CAT_CARRIER ||
           symbol == ENT_OBSERVATION_TOKEN;
}

bool saveGameStateToFile(const char* filename, int playerFloor, int playerRoom,int energy, int time, int score, const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    if (filename == nullptr || filename[0] == '\0' || inventory == nullptr ||
        objectives == nullptr || roomEntities == nullptr || entityCounts == nullptr ||
        inventoryCount < 0 || inventoryCount > MAX_INVENTORY_CAPACITY ||
        playerFloor < 1 || playerFloor > NUM_FLOORS ||
        playerRoom < 1 || playerRoom > ROOMS_PER_FLOOR ||
        energy < 0 || energy > MAX_ENERGY || time < 0 || time > MAX_TIME ||
        score < 0 || score > 9999 || emergencyTripsLeft < 0 || emergencyTripsLeft > 3){
        return false;
    }
    for (int i = 0; i < inventoryCount; i++){
        if (!isKnownSymbol(inventory[i])) return false;
    }
    for (int f = 0; f < NUM_FLOORS; f++){
        for (int r = 0; r < ROOMS_PER_FLOOR; r++){
            if (entityCounts[f][r] < 0 || entityCounts[f][r] > MAX_ENTITIES_PER_ROOM){
                return false;
            }
            for (int e = 0; e < entityCounts[f][r]; e++){
                if (!isKnownSymbol(roomEntities[f][r][e])) return false;
            }
        }
    }

    ofstream file(filename);
    if (!file) return false;
    file<<"--------------------------------------------"<<endl;
    file<<"PLAYER LOCATION :"<<endl<<endl;
    file << "PLAYER_FLOOR: " << playerFloor << endl;
    file << "PLAYER_ROOM: " << playerRoom << endl;
    file<<"--------------------------------------------"<<endl;
    file<<"\nMORE DETAILS :"<<endl<<endl;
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
    file<<"\n--------------------------------------------"<<endl;
    file<<endl;
    file<<"OBJECTIVES: "<<endl;
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        file << OBJECTIVE_SAVE_KEYS[i] << ": "
             << (objectives[i] ? "COMPLETE" : "INCOMPLETE") << endl;
    }
    file<<"--------------------------------------------"<<endl;
    file<<"ROOM DETAILS :"<<endl<<endl;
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
    if (filename == nullptr || inventory == nullptr || objectives == nullptr ||roomEntities == nullptr || entityCounts == nullptr){
            return false;
        }

    ifstream file(filename);
    if (!file) return false;

    int loadedFloor = 0;
    int loadedRoom = 0;
    int loadedEnergy = 0;
    int loadedTime = 0;
    int loadedScore = 0;
    int loadedTrips = 0;
    char loadedInventory[MAX_INVENTORY_CAPACITY] = {};
    int loadedInventoryCount = 0;
    bool loadedObjectives[NUM_OBJECTIVES] = {};
    bool seenLegacyObjectives = false;
    bool seenObjectiveFlags[NUM_OBJECTIVES] = {};
    int objectiveFlagCount = 0;
    bool seenFloor = false;
    bool seenRoom = false;
    bool seenEnergy = false;
    bool seenTime = false;
    bool seenScore = false;
    bool seenTrips = false;
    bool seenInventory = false;
    bool seenRooms[NUM_FLOORS][ROOMS_PER_FLOOR] = {};
    char loadedEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM] = {};
    int loadedCounts[NUM_FLOORS][ROOMS_PER_FLOOR] = {};
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
                loadedEntities[f][r][e] = ENT_NONE;
        }
    }

    char line[MAX_LINE_LEN];
    char key[MAX_LINE_LEN];
    char value[MAX_LINE_LEN];
    while(file.getline(line, MAX_LINE_LEN)){
        if(!splitLine(line, key, value)){
            continue;
        }
        int f = 0;
        int r = 0;
        if(stringEquals(key, "PLAYER_FLOOR")){
            if(seenFloor || !parseIntValue(value, loadedFloor)){
                return false;
            }
            seenFloor= true;
        }else if(stringEquals(key, "PLAYER_ROOM")){
            if(seenRoom || !parseIntValue(value, loadedRoom)){
                return false;
            }
            seenRoom = true;
        }else if(stringEquals(key, "ENERGY")) {
            if (seenEnergy || !parseIntValue(value, loadedEnergy) ||
                loadedEnergy < 0 || loadedEnergy > MAX_ENERGY) return false;
            seenEnergy = true;
        }else if(stringEquals(key, "TIME")) {
            if(seenTime || !parseIntValue(value, loadedTime) || loadedTime < 0 || loadedTime > MAX_TIME){
                return false;
            }
            seenTime = true;
        }
        else if (stringEquals(key, "SCORE")) {
            if(seenScore || !parseIntValue(value, loadedScore) || loadedScore < 0 || loadedScore > 9999){
                return false;
            }
            seenScore = true;
        }
        else if (stringEquals(key, "EMERGENCY_TRIPS")) {
            if (seenTrips || !parseIntValue(value, loadedTrips) || loadedTrips < 0 || loadedTrips > 3){
                return false;
            }
            seenTrips = true;
        }
        else if (stringEquals(key, "INVENTORY")) {
            if(seenInventory){
                return false;
            }
            seenInventory = true;
            if(!stringEquals(value, "NONE")){
                for(int i=0; value[i]!='\0'; i++){
                    if(loadedInventoryCount >= MAX_INVENTORY_CAPACITY || !isKnownSymbol(value[i])){
                        return false;
                    }
                    loadedInventory[loadedInventoryCount++] = value[i];
                }
            }
        }
        else if (stringEquals(key, "OBJECTIVES")) {
            if (value[0] == '\0'){
                continue;
            }
            if(seenLegacyObjectives || objectiveFlagCount > 0){
                return false;
            }
            // Accept the previous compact format so existing saves still load.
            int i=0;
            while(value[i]!='\0' && i< NUM_OBJECTIVES){
                if(value[i] != '0' && value[i] != '1'){
                    return false;
                }
                loadedObjectives[i] =value[i]=='1';
                i++;
            }
            if(i!=NUM_OBJECTIVES || value[i]!='\0'){
                return false;
            }
            seenLegacyObjectives=true;
        }
        else if (isRoomKey(key, f, r)) {
            if(seenRooms[f-1][r-1]){
                return false;
            }
            seenRooms[f-1][r-1] =true;
            if(!stringEquals(value, "NONE")){
                for(int i=0; value[i]!= '\0'; i++) {
                    if(i >= MAX_ENTITIES_PER_ROOM || !isKnownSymbol(value[i])){
                        return false;
                    }
                    loadedEntities[f-1][r-1][i]=value[i];
                    loadedCounts[f-1][r-1]++;
                }
            }
        }
        else {
            int objectiveIndex = -1;
            for (int i = 0; i < NUM_OBJECTIVES; i++) {
                if (stringEquals(key, OBJECTIVE_SAVE_KEYS[i])) {
                    objectiveIndex = i;
                    break;
                }
            }
            if (objectiveIndex >= 0) {
                if (seenLegacyObjectives || seenObjectiveFlags[objectiveIndex]) return false;
                if (stringEquals(value, "COMPLETE")) loadedObjectives[objectiveIndex] = true;
                else if (stringEquals(value, "INCOMPLETE")) loadedObjectives[objectiveIndex] = false;
                else return false;
                seenObjectiveFlags[objectiveIndex] = true;
                objectiveFlagCount++;
            }
        }
    }
    if(!file.eof()){
        return false;
    }
    file.close();

    if (!seenFloor || !seenRoom || !seenEnergy || !seenTime || !seenScore ||!seenTrips || !seenInventory ||
        (!seenLegacyObjectives && objectiveFlagCount != NUM_OBJECTIVES) ||
        loadedFloor < 1 || loadedFloor > NUM_FLOORS ||loadedRoom < 1 || loadedRoom>ROOMS_PER_FLOOR){
        return false;
    }
    for(int f= 0; f< NUM_FLOORS; f++){
        for(int r = 0; r < ROOMS_PER_FLOOR; r++){
            if (!seenRooms[f][r]) return false;
        }
    }

    playerFloor=loadedFloor;
    playerRoom=loadedRoom;
    energy=loadedEnergy;
    time=loadedTime;
    score=loadedScore;
    emergencyTripsLeft=loadedTrips;
    inventoryCount=loadedInventoryCount;
    for(int i= 0; i<MAX_INVENTORY_CAPACITY; i++){
        inventory[i]= (i<loadedInventoryCount)? loadedInventory[i] : ENT_NONE;
    }
    for(int i=0; i<NUM_OBJECTIVES; i++){
        objectives[i]=loadedObjectives[i];
    }
    for(int f=0; f<NUM_FLOORS; f++){
        for(int r=0; r<ROOMS_PER_FLOOR; r++){
            entityCounts[f][r] = loadedCounts[f][r];
            for(int e=0; e<MAX_ENTITIES_PER_ROOM; e++){
                roomEntities[f][r][e] = loadedEntities[f][r][e];
            }
        }
    }
    return true;
}

void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory) {
    ofstream file(filename);
    if (!file){
        return;
    }
    const char* result="INCOMPLETE";
    if(victory){
        result="VICTORY";
    }else if(objectives[OBJ_MISSION_FAILED] || remainingEnergy <= 0 || remainingTime <= 0){
        result = "DEFEAT";
    }
    file<<"--------------------------------------------"<<endl;
    file << "===== THE LAST TRAIN: GAME SUMMARY =====" << endl;
    file<<"Result           : "<<result<<endl;
    file << "Final Score      : " << score << endl;
    file << "Remaining Energy : " << remainingEnergy << " / " << MAX_ENERGY << endl;
    file << "Remaining Time   : " << remainingTime << " / " << MAX_TIME<<endl<<endl;
    file<<"--------------------------------------------"<<endl;

    int completed = 0;
    file<<endl<<"Completed Objective Checklist:"<<endl;
    for (int i = 0; i <= OBJ_TRAIN_PREPARED; i++) {
        if(objectives[i]){
            completed++;
        }
        file<<(objectives[i]? "[X] " : "[ ] ")<<OBJECTIVE_NAMES[i]<<endl;
    }
    file<<"--------------------------------------------"<<endl;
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

    file<<"--------------------------------------------"<<endl;
    file<<endl<<"Session Audit:"<<endl;
    if(actionLogCount==0){
        file<<"No commands were recorded."<<endl;
    }else{
        for(int i=0; i<actionLogCount; i++){
            file << actionLog[i] << endl;
        }
    }
    file.close();
}
