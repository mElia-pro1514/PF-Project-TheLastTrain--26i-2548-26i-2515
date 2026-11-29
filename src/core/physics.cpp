#include "physics.h"
#include "util.h"
#include <cstdlib>
// Movement validation and resource adjustments without structures

const char CONN_STAIRS = 'S';
const char CONN_LIFT1  = '1';
const char  CONN_LIFT2  = '2';

static bool isValidRoom(int floorNum, int roomNum){
    return floorNum >= 1 && floorNum <= NUM_FLOORS && roomNum >= 1 && roomNum <= ROOMS_PER_FLOOR;
}

static bool isStairPair(int fromF, int fromR, int toF, int toR){
    if(fromR!=1 || toR!=1){
        return false;
    }
    int blow=fromF;
    int above=toF;
    if(blow>above){
        blow=toF;
        above=fromF;
    }
    if((blow==1 && above==2) || (blow==2 && above==3) || (blow==4 && above==5)){
        return true;
    }
    return false;
}

static bool isLift1Room(int floorNo, int roomNo) {
    return (floorNo == 1 || floorNo == 2) && (roomNo == 2 || roomNo == 3);
}

static bool isLift2Room(int floorNo, int roomNo){
    return roomNo == 4 && (floorNo==2 || floorNo==4 || floorNo==5);
}

bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],char& outConnType) {
 outConnType = CONN_NONE;
    if(horizontalConn==nullptr){
        return false;
    }
    if (fromF < 1 || fromF > NUM_FLOORS || toF < 1 || toF > NUM_FLOORS){
        return false;
    } 
    if (fromR < 1 || fromR > ROOMS_PER_FLOOR || toR < 1 || toR > ROOMS_PER_FLOOR){
        return false;
    }
    if(fromF==toF && fromR==toR){
        return false;      
    }

    if (fromF == toF) {
        if (abs(fromR - toR) != 1){
            return false;
        }
        int left = (fromR < toR) ? fromR : toR;
        char conn = horizontalConn[fromF - 1][left - 1];
          if(conn==CONN_DOOR || conn==CONN_WINDOW || conn==CONN_LOCKED_DOOR){
            outConnType=conn;
            return true;
        }
        if(conn==CONN_SOLID_WALL){
            outConnType=CONN_SOLID_WALL;
        }
        return false;
    }
    if (isStairPair(fromF, fromR, toF, toR)){
        outConnType = CONN_STAIRS;
        return true;
    }
    if (isLift1Room(fromF, fromR) && isLift1Room(toF, toR)) {
        outConnType = CONN_LIFT1;
        return true;
    }
    if (isLift2Room(fromF,fromR) && isLift2Room(toF, toR)){
        outConnType = CONN_LIFT2;
        return true;
    }

    return false;
}

bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational) {
    if(!isValidRoom(targetFloor, targetRoom)){
        return false;
    }

    if (connType == CONN_SOLID_WALL) return false;

    if (connType == CONN_LOCKED_DOOR) {
        return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
    }

    if (connType == CONN_LIFT2) {
        if (lift2Operational) {
            return hasItem(inventory, inventoryCount, ENT_LIFT_PASS);
        }
        return hasItem(inventory, inventoryCount, ENT_EMERGENCY_CARD)
               && emergencyTripsLeft > 0;
    }
    if(connType == CONN_DOOR || connType == CONN_WINDOW ||connType == CONN_STAIRS ||connType == CONN_LIFT1) {
        return true;
    }

    return false;
}
void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime) {
    energy = clampInt(energy + deltaEnergy, 0, MAX_ENERGY);
    time   = clampInt(time + deltaTime, 0, MAX_TIME);
}
void applyScoreDelta(int& score, int deltaScore) {
    score = clampInt(score+deltaScore, 0, 9999);
}
bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol) {
     if(inventory==nullptr || inventoryCount<0 || inventoryCount>MAX_INVENTORY_CAPACITY){
        return false;
    }
    for (int i = 0; i < inventoryCount; i++) {
        if (inventory[i] == itemSymbol) return true;
    }
    return false;
}
bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    if (inventoryCount >= MAX_INVENTORY_CAPACITY || inventoryCount<0||inventory==nullptr) return false;
    inventory[inventoryCount] = itemSymbol;
    inventoryCount++;
    return true;
}
bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    if (inventoryCount>MAX_INVENTORY_CAPACITY || inventoryCount<=0|| inventory==nullptr|| itemSymbol == ENT_NONE){
        return false;
    }
    int pos = -1;
    for (int i = 0; i < inventoryCount; i++) {
        if (inventory[i] == itemSymbol) {
            pos = i;
            break;
        }
    }
    if (pos == -1){
        return false;
    }
    for (int j = pos; j < inventoryCount - 1; j++) {
        inventory[j] = inventory[j + 1];
    }
    inventoryCount--;
     inventory[inventoryCount] = ENT_NONE;
    return true;
}