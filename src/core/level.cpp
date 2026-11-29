#include "level.h"
#include "physics.h"
#include "util.h"       
#include <fstream>
using namespace std;
// Modular implementation using primitive arrays for map parsing and verification
static bool isRoomToken(const char* s){
    if (s == nullptr || s[0] == '\0' || s[1] == '\0' || s[2] == '\0' ||
        s[3] == '\0' || s[4] == '\0'){
        return false;
    }
    return s[0] == 'F' && s[1] >= '1' && s[1] <= '0' + NUM_FLOORS && s[2] == '-' && s[3] == 'R' && s[4] >= '1' && s[4] <= '0' + ROOMS_PER_FLOOR;
}
static int findRoomTokens(const char* line, int start[], int& floorNum){
    if (line==nullptr || start==nullptr){
        return 0;
    }    
    int found = 0;
    for(int i=0; line[i]!='\0'; i++){
        if(isRoomToken(&line[i]) && found<ROOMS_PER_FLOOR)        {
            start[found] = i;
            floorNum = line[i+1]-'0';
            found++;
            i+=4;
        }
    }
    return found;
}

static char readConnection(const char* line, int from, int to){
    if(line==nullptr|| from<0|| from>to){
        return CONN_NONE;
    }
    for(int i=from;i<to && line[i]!='\0'; i++){
        if(line[i]=='D'){
            return CONN_DOOR;
        }else if(line[i]=='W'){
            return CONN_WINDOW;
        }else if(line[i]=='#'){
            return CONN_SOLID_WALL;
        }else if(line[i]=='L'){
            if (line[i+1] != '\0'){
                if(line[i+1]=='1'|| line[i+1]=='2'){
                 return CONN_NONE;
                }
            }
            return CONN_LOCKED_DOOR;
        }
    }
     return CONN_NONE;
}

static bool isEntitySymbol(char c){
    if(c==ENT_MASTER_KEY|| c==ENT_ENERGY_PACK|| c==ENT_EMERGENCY_TOOLKIT|| c==ENT_CLUE_4|| c==ENT_FUSE|| c==ENT_CAT|| c==ENT_CONTROL_PANEL|| c==ENT_LIFT_PASS|| c==ENT_PASSENGER|| c==ENT_MEDICAL_KIT|| c==ENT_EMERGENCY_CARD|| c==ENT_CLUE_2|| c==ENT_CLUE_7|| c==ENT_CABINET_TRAIN_KEY|| c==ENT_CAT_CARRIER|| c==ENT_OBSERVATION_TOKEN){
        return true;
    }
        return false;
}

static void readEntityLine(const char* line, const int starts[], int floorIndex, char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){
    if(line==nullptr||starts==nullptr||floorIndex<0||floorIndex>=NUM_FLOORS){
        return;
    }
    int leng=0;
    while(line[leng]!='\0'){
        leng++;
    }
    int limit=starts[ROOMS_PER_FLOOR-1]+12;
    for(int i=starts[0];i<leng && i<limit;i++){
        if(!isEntitySymbol(line[i])){
            continue;
        }
        int room=0;
        for (int r = 0; r < ROOMS_PER_FLOOR; r++){
            if(i>=starts[r]){
                room=r;
            }
        }
        int copies = (line[i] == ENT_ENERGY_PACK) ? 2 : 1;
        for(int k = 0; k < copies; k++){
            if(entityCounts[floorIndex][room] < MAX_ENTITIES_PER_ROOM){
                roomEntities[floorIndex][room][entityCounts[floorIndex][room]] = line[i];
                entityCounts[floorIndex][room]++;
            }
        }
    }
}

static bool parseYesNo(const char* text, bool& outValue){
    if (stringEquals(text, "YES")){
        outValue = true;
        return true;
    }
    if (stringEquals(text, "NO")){
        outValue = false;
        return true;
    }
    return false;
}


bool loadBuildingMap(const char* filename, char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){
    if (filename==nullptr){
        return false;
    }
    ifstream file(filename);
    if (!file){
        return false;
    }
    for(int i=0; i<NUM_FLOORS; i++){
        for(int j=0; j<ROOMS_PER_FLOOR-1; j++){
            horizontalConn[i][j] = CONN_NONE;
        }
        for(int j=0; j<ROOMS_PER_FLOOR; j++){
            entityCounts[i][j] = 0;
            for(int k=0; k<MAX_ENTITIES_PER_ROOM; k++){
                roomEntities[i][j][k] = ENT_NONE;
            }
        }
    }

    char line[MAX_LINE_LEN];
    int starts[ROOMS_PER_FLOOR];
    int floorNum = 0;
    int floorIndex = 0;
    int floorsSeen = 0;
    bool floorSeen[NUM_FLOORS] = {};
    bool expectItems = false;

    while(file.getline(line, MAX_LINE_LEN)){
        if (expectItems){
            readEntityLine(line, starts, floorIndex, roomEntities,entityCounts);
            expectItems = false;
            continue;
        }
       if (findRoomTokens(line, starts, floorNum) == ROOMS_PER_FLOOR){
            floorIndex = floorNum - 1;
            if (floorSeen[floorIndex]){
                return false;        
            }
            floorSeen[floorIndex] = true;

            for (int c=0; c<ROOMS_PER_FLOOR-1; c++){
                horizontalConn[floorIndex][c] = readConnection(line, starts[c]+5, starts[c+1]);
            }
            floorsSeen++;
            expectItems = true;
        }
    }
    if (file.bad() || (file.fail() && !file.eof())){
        return false;
    }
    return floorsSeen == NUM_FLOORS && !expectItems;
}

bool loadInitialState(const char* filename,int& playerFloor, int& playerRoom,int& energy, int& time, int& score,char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft){
    if (filename == nullptr){
        return false;
    }
    ifstream file(filename);
    if(!file){
        return false;
    }

    playerFloor = 0;   
    playerRoom = 0;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    inventoryCount = 0;   
     
    for(int i=0; i<MAX_INVENTORY_CAPACITY; i++){
        inventory[i] = ENT_NONE;
    }
    for (int i=0; i<NUM_OBJECTIVES; i++){
        objectives[i] = false;
    }
    emergencyTripsLeft = 0;

    char line[MAX_LINE_LEN];
    char key[64];
    char value[64];
    while (file.getline(line, MAX_LINE_LEN)){
        if(!splitkeyvalue(line, key, 64, value, 64)){
            continue;   
        }
        int number = 0;
        if (stringEquals(key, "INITIAL_ENERGY")){
            if (!parseIntValue(value, number)){
                return false;         
            }
            energy = clampInt(number, 0, MAX_ENERGY);
        } else if (stringEquals(key, "INITIAL_TIME")){
            if (!parseIntValue(value, number)){
                return false;
            }
            time = clampInt(number, 0, MAX_TIME);
        } else if (stringEquals(key, "INITIAL_SCORE")){
            if (!parseIntValue(value, number)){
                return false;
            }
            score = clampInt(number, 0, 9999);
        }else if(stringEquals(key, "START_ROOM")){
            if(isRoomToken(value) && value[5]=='\0'){
                playerFloor = value[1] - '0';
                playerRoom = value[4] - '0';
            }
        } else if (stringEquals(key, "PASSENGER_RESCUED") ||stringEquals(key, "CAT_RESCUED") ||stringEquals(key, "CABINET_UNLOCKED") ||stringEquals(key, "TRAIN_KEY_COLLECTED") ||stringEquals(key, "FUSE_INSTALLED") ||stringEquals(key, "LIFT_PASS_COLLECTED") ||stringEquals(key, "TRAIN_PREPARED")) {
            bool valueFlag = false;
            if (!parseYesNo(value, valueFlag)) {
                return false;
            }
            if (stringEquals(key, "PASSENGER_RESCUED")) {
                objectives[OBJ_PASSENGER_RESCUED] = valueFlag;
            } else if (stringEquals(key, "CAT_RESCUED")) {
                objectives[OBJ_CAT_SECURED] = valueFlag;
            } else if (stringEquals(key, "CABINET_UNLOCKED")) {
                objectives[OBJ_CABINET_UNLOCKED] = valueFlag;
            } else if (stringEquals(key, "TRAIN_KEY_COLLECTED")) {
                objectives[OBJ_TRAIN_KEY] = valueFlag;
            } else if (stringEquals(key, "FUSE_INSTALLED")) {
                objectives[OBJ_FUSE_INSTALLED] = valueFlag;
            } else if (stringEquals(key, "LIFT_PASS_COLLECTED")) {
                objectives[OBJ_LIFT_PASS] = valueFlag;
            } else {
                objectives[OBJ_TRAIN_PREPARED] = valueFlag;
            }
        }
    }
    return true;
}

bool validateStartingRoom(int startFloor, int startRoom,const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]){
    if(startFloor<1 || startFloor>NUM_FLOORS){
        return false;
    }
    if (startRoom<1 || startRoom>ROOMS_PER_FLOOR){
        return false;
    }
    for (int floorNo = 1; floorNo <= NUM_FLOORS; floorNo++){
        for (int roomNo = 1; roomNo <= ROOMS_PER_FLOOR; roomNo++){
            char connection = CONN_NONE;
            if (isDirectlyConnected(startFloor, startRoom, floorNo, roomNo,
                                    horizontalConn, connection) &&
                connection != CONN_LOCKED_DOOR){
                return true;
            }
        }
    }
    return false;
}

const char* getEntityName(char entitySymbol){
    if(entitySymbol== ENT_MASTER_KEY){ 
        return "Master Key";
    }
    if(entitySymbol== ENT_ENERGY_PACK){ 
        return "Energy Pack";
    }
    if(entitySymbol== ENT_EMERGENCY_TOOLKIT){ 
        return "Emergency Toolkit";
    }
    if(entitySymbol== ENT_CLUE_4){ 
        return "Clue Digit 4";
    }
    if(entitySymbol== ENT_FUSE){ 
        return "Fuse";
    }
    if(entitySymbol== ENT_CAT){ 
        return "Stranded Cat";
    }
    if(entitySymbol== ENT_CONTROL_PANEL){ 
        return "Control Panel Terminal";
    }
    if(entitySymbol== ENT_LIFT_PASS){ 
        return "Lift Pass";
    }
    if(entitySymbol== ENT_PASSENGER){ 
        return "Stranded Passenger";
    }
    if(entitySymbol== ENT_MEDICAL_KIT){ 
        return "Medical Kit";
    }
    if(entitySymbol== ENT_EMERGENCY_CARD){ 
        return "Emergency Access Card";
    }
    if(entitySymbol== ENT_CLUE_2){ 
        return "Clue Digit 2";
    }
    if(entitySymbol== ENT_CLUE_7){ 
        return "Clue Digit 7";
    }
    if(entitySymbol== ENT_CABINET_TRAIN_KEY){ 
        return "Cabinet / Train Key";
    }
    if(entitySymbol== ENT_CAT_CARRIER){ 
        return "Cat Carrier";
    }
    if(entitySymbol== ENT_OBSERVATION_TOKEN){ 
        return "Observation Token";
    }
    return "Unknown item";
}
