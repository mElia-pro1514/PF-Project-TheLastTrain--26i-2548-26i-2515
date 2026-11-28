#include "physics.h"
#include "util.h"
#include <cstdlib>
// Movement validation and resource adjustments without structures

const char CONN_STAIRS = 'S';
const char CONN_LIFT1  = '1';
const char CONN_LIFT2  = '2';
static bool isPair(int f1, int r1, int f2, int r2, int a, int b, int c, int d) {
    if (f1 == a && r1 == b && f2 == c && r2 == d) return true;
    if (f1 == c && r1 == d && f2 == a && r2 == b) return true;
    return false;
}

static bool isLift1Room(int floorNo, int roomNo) {
    return (floorNo == 1 || floorNo == 2) && (roomNo == 2 || roomNo == 3);
}
bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType) {
 outConnType = CONN_NONE;

    if (fromF < 1 || fromF > NUM_FLOORS || toF < 1 || toF > NUM_FLOORS) return false;
    if (fromR < 1 || fromR > ROOMS_PER_FLOOR || toR < 1 || toR > ROOMS_PER_FLOOR) return false;

    if (fromF == toF) {
        if (abs(fromR - toR) != 1) return false;
        int left = (fromR < toR) ? fromR : toR;
        char c = horizontalConn[fromF - 1][left - 1];
        if (c == CONN_NONE || c == CONN_SOLID_WALL) return false;
        outConnType = c;                  
        return true;
    }
    if (isPair(fromF, fromR, toF, toR, 1, 1, 2, 1) ||
        isPair(fromF, fromR, toF, toR, 2, 1, 3, 1) ||
        isPair(fromF, fromR, toF, toR, 4, 1, 5, 1)) {
        outConnType = CONN_STAIRS;
        return true;
    }
    if (isLift1Room(fromF, fromR) && isLift1Room(toF, toR)) {
        outConnType = CONN_LIFT1;
        return true;
    }
    if (isPair(fromF, fromR, toF, toR, 2, 4, 4, 4) ||
        isPair(fromF, fromR, toF, toR, 4, 4, 5, 4) ||
        isPair(fromF, fromR, toF, toR, 2, 4, 5, 4)) {
        outConnType = CONN_LIFT2;
        return true;
    }

    return false;
}
bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational) {
    (void)targetFloor;
    (void)targetRoom;

    if (connType == CONN_NONE || connType == CONN_SOLID_WALL) return false;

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
    return true;
}
void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime) {
    energy = clampInt(energy + deltaEnergy, 0, MAX_ENERGY);
    time   = clampInt(time + deltaTime, 0, MAX_TIME);
}
void applyScoreDelta(int& score, int deltaScore) {
    score = score + deltaScore;
}
bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol) {
    for (int i = 0; i < inventoryCount; i++) {
        if (inventory[i] == itemSymbol) return true;
    }
    return false;
}
bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    if (inventoryCount >= MAX_INVENTORY_CAPACITY) return false;
    inventory[inventoryCount] = itemSymbol;
    inventoryCount++;
    return true;
}
bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    int pos = -1;
    for (int i = 0; i < inventoryCount; i++) {
        if (inventory[i] == itemSymbol) {
            pos = i;
            break;
        }
    }
    if (pos == -1) return false;
    for (int j = pos; j < inventoryCount - 1; j++) {
        inventory[j] = inventory[j + 1];
    }
    inventoryCount--;
    return true;
}