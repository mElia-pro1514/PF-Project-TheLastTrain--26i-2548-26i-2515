#include "simulator.h"
#include "level.h"
#include "logger.h"
#include "viewer_iface.h"
#include <iostream>
using namespace std;
int main() {
    // Player State Primitives
    int playerFloor = 1;
    int playerRoom = 1;
    int energy = INITIAL_ENERGY;
    int time = INITIAL_TIME;
    int score = INITIAL_SCORE;
    
    char inventory[MAX_INVENTORY_CAPACITY];
    int inventoryCount = 0;
    int emergencyTripsLeft = 0;

    // Objective State Booleans
    bool objectives[NUM_OBJECTIVES] = { false };

    // Building Connectivity & Entity Parallel Matrices
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1];
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR] = { 0 };

    const char* mapFile = "data/building.txt";
    const char* initStateFile = "data/initial-state.txt";

    if (!loadBuildingMap(mapFile, horizontalConn, roomEntities, entityCounts)) {
        cerr << "Error: Could not load " << mapFile << "\n";
        return 1;
    }

    if (!loadInitialState(initStateFile, playerFloor, playerRoom, energy, time, score,
                          inventory, inventoryCount, objectives, emergencyTripsLeft)) {
        cerr << "Error: Could not load " << initStateFile << "\n";
        return 1;
    }

        if(playerFloor==0 || playerRoom==0) {
            while(true){
                cout<<"===========================================================\n\n";
                cout<<"\tWelcome to Our Game!...\n";
                cout<<"\tT H E   L A S T   T R A I N\n";
                cout<<"===========================================================\n\n";
                cout<<"Choose starting floor and room (example: 1 1): ";
                if(!(cin>>playerFloor>>playerRoom)){
                    if(cin.eof()){
                    return 0;
                    }
                    cin.clear();
                    cin.ignore(10000, '\n');
                    cout<<"Enter two numbers.\n";
                    continue;
                }
                if(validateStartingRoom(playerFloor, playerRoom, horizontalConn)){
                    break;
                }
                cout<<"That room is invalid or has no exit. Try again.\n";
            }
            cin.ignore(10000, '\n');
        }

    runSimulation(playerFloor, playerRoom, energy, time, score,
                  inventory, inventoryCount, objectives, emergencyTripsLeft,
                  horizontalConn, roomEntities, entityCounts);

    return 0;
}
