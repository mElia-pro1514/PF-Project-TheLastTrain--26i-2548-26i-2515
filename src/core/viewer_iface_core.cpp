#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>
using namespace std;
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
void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft) {
    printHeader("STATUS");
    cout << "Location        : F" << playerFloor << "-R" << playerRoom << endl;
    cout << "Energy          : " << energy << " / " << MAX_ENERGY << endl;
    cout << "Time            : " << time << " / " << MAX_TIME << endl;
    cout << "Score           : " << score << endl;
    cout << "Emergency Trips : " << emergencyTripsLeft << endl;

    cout << "Inventory (" << inventoryCount << "/" << MAX_INVENTORY_CAPACITY << "): ";
    if (inventoryCount == 0) {
        cout << "empty";
    }
    for (int i = 0; i < inventoryCount; i++) {
        cout << inventory[i] << " (" << getEntityName(inventory[i]) << ")  ";
    }
    cout << endl;
}
void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount) {
    cout << "--- Room F" << floor << "-R" << room << " ---" << endl;

    if (entityCount == 0) {
        cout << "Nothing here." << endl;
        return;
    }

    for (int i = 0; i < entityCount; i++) {
        char symbol = roomEntities[floor - 1][room - 1][i];
        cout << "  " << symbol << " : " << getEntityName(symbol) << endl;
    }
}
void renderAsciiBuilding(int playerFloor, int playerRoom) {
    printHeader("BUILDING MAP");

    for (int f = NUM_FLOORS; f >= 1; f--) {          
        cout << "F" << f << "  ";
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
            if (f == playerFloor && r == playerRoom) {
                cout << "[ P ]";
            } else {
                cout << "[ . ]";
            }
        }
        cout << endl;
    }
    cout << "     R1   R2   R3   R4" << endl;
}
void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES]) {
    printHeader("OBJECTIVES");

    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        cout << (objectives[i] ? "[X] " : "[ ] ") << OBJECTIVE_NAMES[i] << endl;
    }
}