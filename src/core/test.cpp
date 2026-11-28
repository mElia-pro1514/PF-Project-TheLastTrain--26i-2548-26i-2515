#include "level.h"
#include <iostream>
using namespace std;

int main() {
    char conn[NUM_FLOORS][ROOMS_PER_FLOOR - 1];
    char ents[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int counts[NUM_FLOORS][ROOMS_PER_FLOOR];
    if (!loadBuildingMap("data/building.txt", conn, ents, counts)) {
        cout << "MAP LOAD FAILED\n";
        return 1;
    }
    for (int f = NUM_FLOORS - 1; f >= 0; f--) {
        cout << "F" << f + 1 << " conn: ";
        for (int c = 0; c < ROOMS_PER_FLOOR - 1; c++) cout << "[" << conn[f][c] << "]";
        cout << "   items: ";
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            cout << "R" << r + 1 << "=";
            for (int e = 0; e < counts[f][r]; e++) cout << ents[f][r][e];
            cout << " ";
        }
        cout << "\n";
    }
    return 0;
}