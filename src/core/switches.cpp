    #include "switches.h"
    #include "physics.h"
    #include "util.h"

    // Door lock mechanics, lifts, and cabinet verification without structures

    bool canUseLift1(int fromFloor, int toFloor){
    if(fromFloor==toFloor){
        return false;
    }
    return (fromFloor == 1 || fromFloor == 2) && (toFloor == 1 || toFloor == 2);
    }
    static bool islift2Floor(int FloorNum){
        return FloorNum==2 || FloorNum==4 || FloorNum==5; 
    }
    bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft){
    if(fromFloor==toFloor || !(islift2Floor(fromFloor)) || !(islift2Floor(toFloor))){
        return false;
    }
    return lift2Operational || emergencyTripsLeft>0; //yes In your simulator's Lift 2 movement code, the deduction should follow this logic: if (!lift2Operational){    emergencyTripsLeft--;} Only deduct after canUseLift2() has confirmed that the journey is allowed.

    }

    bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount){
    return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
    }

    bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES], int& score){
        if(inventory==nullptr||objectives==nullptr){
            return false;
        }
        if(objectives[OBJ_FUSE_INSTALLED] || !hasItem(inventory,inventoryCount,ENT_FUSE)){
            return false;
        }
        removeItem(inventory,inventoryCount,ENT_FUSE);
        objectives[OBJ_FUSE_INSTALLED]=true;
        applyScoreDelta(score,SCORE_INSTALL_FUSE);
        if(objectives[OBJ_LIFT_PASS]){
            objectives[OBJ_LIFT2_ACTIVE]=true;
        }
        return true;
    }



    bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES]){
        if(enteredCode==nullptr || objectives==nullptr){
            return false;
        }
        if(!(objectives[OBJ_CLUE_4]) || !(objectives[OBJ_CLUE_2]) || !(objectives[OBJ_CLUE_7])){
            return false;
        }
        return stringEquals(enteredCode, CABINET_CODE);
    }