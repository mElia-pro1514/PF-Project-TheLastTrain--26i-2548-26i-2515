    #include "simulator.h"
    #include "physics.h"
    #include "switches.h"
    #include "logger.h"
    #include "viewer_iface.h"
    #include "level.h"
    #include "util.h"
    #include <iostream>
    #include <cstdio>
    #include <fstream>
    using namespace std;

    static char gameMessage[MAX_LINE_LEN]="Welcome aboard. Enter a command.";

    static void setGameMessage(const char* message){
        int i=0;
        if(message==nullptr){
            message="";
        }
        while(message[i]!='\0' && i< (MAX_LINE_LEN-1)){
            gameMessage[i]=message[i];
            i++;
        }
        gameMessage[i]='\0';
    }

    static void appendMessage(char message[MAX_LINE_LEN], const char* text){
        int length=0;
        while(message[length]!='\0' && length<MAX_LINE_LEN - 1){
            length++;
        }
        if(length>0 && message[length-1]!=' ' && length<(MAX_LINE_LEN-2)){
            message[length++]=',';
            message[length++]=' ';
        }
        int i=0;
        while(text!=nullptr &&text[i]!='\0' &&length<(MAX_LINE_LEN-1)){
            message[length++]=text[i++];
        }
        message[length]='\0';
    }

    static bool validRoom(int floorNo, int roomNo){
        return floorNo >= 1 && floorNo <= NUM_FLOORS &&
            roomNo >= 1 && roomNo <= ROOMS_PER_FLOOR;
    }

    static bool roomHasItem(const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int floorNo, int roomNo, int entityCount, char symbol){
        if(roomEntities==nullptr || !validRoom(floorNo, roomNo) || entityCount < 0 || entityCount > MAX_ENTITIES_PER_ROOM){
            return false;
        }

        for(int i=0; i < entityCount; i++){
            if(roomEntities[floorNo-1][roomNo-1][i]==symbol){
                return true;
            }
        }
        return false;
    }

    static bool removeRoomItem(char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int floorNo, int roomNo, int& entityCount, char symbol){
        if(!roomHasItem(roomEntities, floorNo, roomNo, entityCount, symbol)){
            return false;
        }
        int index=0;
        while(roomEntities[floorNo-1][roomNo-1][index]!= symbol){
            index++;
        }
        for(int i=index; i<entityCount-1; i++){
            roomEntities[floorNo-1][roomNo-1][i]=roomEntities[floorNo-1][roomNo-1][i+1];
        }
        entityCount--;
        roomEntities[floorNo-1][roomNo-1][entityCount]=ENT_NONE;
        return true;
    }

    bool handleMoveCommand(int targetFloor, int targetRoom,
                        int& currentFloor, int& currentRoom,
                        int& energy, int& time,
                        const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                        const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                        int& emergencyTripsLeft, bool lift2Operational){
        char connection=CONN_NONE;
        if(!validRoom(targetFloor, targetRoom) || !isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom,horizontalConn, connection)){
            setGameMessage("Those rooms are not directly connected.");
            return false;
        }
        if(!canTraverse(targetFloor, targetRoom, connection, inventory, inventoryCount, emergencyTripsLeft, lift2Operational)){
            setGameMessage("You do not have access to that route.");
            return false;
        }

        int energyCost=COST_MOVE_ORDINARY_ENERGY;
        int timeCost=COST_MOVE_ORDINARY_TIME;
        if(connection==CONN_WINDOW){
            energyCost=COST_MOVE_WINDOW_ENERGY;
            timeCost=COST_MOVE_WINDOW_TIME;
        }else if(connection=='1' || connection=='2'){
            energyCost=COST_MOVE_LIFT_ENERGY;
            timeCost=COST_MOVE_LIFT_TIME;
        }

        int fromFloor=currentFloor;
        int fromRoom=currentRoom;
        const char* route="door";
        if(connection==CONN_WINDOW)
            route="window";
        else if(connection==CONN_LOCKED_DOOR)
            route="locked door";
        else if(connection=='S')
            route="stairs";
        else if(connection=='1')
            route="Lift 1";
        else if(connection=='2')
            route=lift2Operational? "Lift 2" : "emergency Lift 2";

        applyResourceDelta(energy, time, energyCost, timeCost);
        if(connection==CONN_LOCKED_DOOR)
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        if(connection=='2' && !lift2Operational){
            emergencyTripsLeft--;
        }
        currentFloor=targetFloor;
        currentRoom=targetRoom;
        char message[MAX_LINE_LEN];
        snprintf(message, MAX_LINE_LEN, "Moved from F%d-R%d to F%d-R%d via %s.",fromFloor, fromRoom, currentFloor, currentRoom, route);
        setGameMessage(message);
        return true;
    }


    bool handleInspectCommand(int currentFloor, int currentRoom,
                            int& energy, int& time,
                            const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                            int entityCount,
                            bool objectives[NUM_OBJECTIVES], int& score){
        if(roomEntities==nullptr || !validRoom(currentFloor, currentRoom) || objectives==nullptr ||entityCount<0 || entityCount>MAX_ENTITIES_PER_ROOM){
            setGameMessage("Cannot inspect this room.");
            return false;
        }

        applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
        char message[MAX_LINE_LEN];
        if(entityCount==0)
            snprintf(message, MAX_LINE_LEN, "Inspected F%d-R%d: no items found.", currentFloor, currentRoom);
        else
            snprintf(message, MAX_LINE_LEN, "Inspected F%d-R%d. Found: ", currentFloor, currentRoom);

        for(int i=0; i<entityCount; i++){
            char symbol=roomEntities[currentFloor-1][currentRoom-1][i];
            int clueObjective=-1;
            if(symbol==ENT_CLUE_4)
                clueObjective=OBJ_CLUE_4;
            else if(symbol==ENT_CLUE_2)
                clueObjective=OBJ_CLUE_2;
            else if(symbol==ENT_CLUE_7)
                clueObjective=OBJ_CLUE_7;

            bool newClue=clueObjective >= 0 && !objectives[clueObjective];
            if(newClue){
                objectives[clueObjective]=true;
                applyScoreDelta(score, SCORE_CLUE_FOUND);
            }

            char detail[MAX_NAME_LEN+32];
            snprintf(detail, sizeof(detail), "%c (%s)%s", symbol, getEntityName(symbol),newClue ? "; clue recorded, +10 score" : "");
            appendMessage(message, detail);
        }
        setGameMessage(message);
        return true;
    }

    bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                            int& energy, int& time, int& score,
                            char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                            int& entityCount,
                            char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                            bool objectives[NUM_OBJECTIVES]){
        if(roomEntities==nullptr || inventory==nullptr || objectives==nullptr ||!roomHasItem(roomEntities, currentFloor,currentRoom, entityCount, itemSymbol)){
            setGameMessage("That item is not in this room.");
            return false;
        }

        bool passenger= itemSymbol==ENT_PASSENGER;
        bool cat= itemSymbol==ENT_CAT;
        bool instantItem= itemSymbol==ENT_ENERGY_PACK ||itemSymbol==ENT_EMERGENCY_TOOLKIT ||itemSymbol==ENT_OBSERVATION_TOKEN;
        bool carryItem=itemSymbol==ENT_MASTER_KEY || itemSymbol==ENT_FUSE ||itemSymbol==ENT_LIFT_PASS || itemSymbol==ENT_MEDICAL_KIT || itemSymbol==ENT_EMERGENCY_CARD || itemSymbol==ENT_CAT_CARRIER;

        if(passenger && (currentFloor != 4 || currentRoom != 1 || !hasItem(inventory, inventoryCount, ENT_MEDICAL_KIT) ||
                        objectives[OBJ_PASSENGER_RESCUED])){
            setGameMessage("The passenger needs the Medical Kit in F4-R1.");
            return false;
        }
        if(cat && (currentFloor != 3 || currentRoom != 3 ||!hasItem(inventory, inventoryCount, ENT_CAT_CARRIER) || objectives[OBJ_CAT_SECURED])){
            setGameMessage("The stranded cat needs the Cat Carrier in F3-R3.");
            return false;
        }
        if(carryItem && inventoryCount >= MAX_INVENTORY_CAPACITY){
            setGameMessage("Your inventory is full.");
            return false;
        }
        if(!instantItem && !passenger && !cat && !carryItem){
            setGameMessage("Inspect clues; use the cabinet or Control Panel directly.");
            return false;
        }

        bool keyPoints=itemSymbol==ENT_MASTER_KEY && !objectives[OBJ_MASTER_KEY];
        bool passPoints=itemSymbol==ENT_LIFT_PASS && !objectives[OBJ_LIFT_PASS];
        int energyBefore=energy;
        int timeBefore=time;

        if(carryItem && !addItem(inventory, inventoryCount, itemSymbol)){
            return false;
        }
        if(!instantItem){
            applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
        }
        removeRoomItem(roomEntities, currentFloor, currentRoom, entityCount, itemSymbol);

        if(itemSymbol==ENT_ENERGY_PACK)
            applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
        else if(itemSymbol==ENT_EMERGENCY_TOOLKIT)
            applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
        else if(itemSymbol==ENT_OBSERVATION_TOKEN)
            applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
        else if(passenger){
            removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
            objectives[OBJ_PASSENGER_RESCUED]=true;
            applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
        }else if(cat){

            removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);
            objectives[OBJ_CAT_SECURED]=true;
            applyScoreDelta(score, SCORE_SECURE_CAT);
        }else if(itemSymbol==ENT_MASTER_KEY && !objectives[OBJ_MASTER_KEY]){
            
            objectives[OBJ_MASTER_KEY]=true;
            applyScoreDelta(score, SCORE_KEY_COLLECT);
        }else if(itemSymbol==ENT_FUSE)
            objectives[OBJ_FUSE_COLLECTED]=true;
        else if(itemSymbol==ENT_LIFT_PASS && !objectives[OBJ_LIFT_PASS]){
            objectives[OBJ_LIFT_PASS]=true;
            applyScoreDelta(score, SCORE_LIFT_PASS);
            if(objectives[OBJ_FUSE_INSTALLED]) objectives[OBJ_LIFT2_ACTIVE]=true;
        }else if(itemSymbol==ENT_CAT_CARRIER)
            objectives[OBJ_CAT_CARRIER]=true;

        char message[MAX_LINE_LEN];
        if(passenger){
            snprintf(message, MAX_LINE_LEN, "Rescued passenger with Medical Kit (%%); +%d score.", SCORE_RESCUE_PASSENGER);
        }
        else if(cat){
            snprintf(message, MAX_LINE_LEN, "Secured cat with Carrier (@); +%d score.", SCORE_SECURE_CAT);
        }
        else if(itemSymbol==ENT_ENERGY_PACK){
            snprintf(message, MAX_LINE_LEN, "Collected Energy Pack (%c); Energy +%d.",itemSymbol, energy - energyBefore);
        }
        else if(itemSymbol==ENT_EMERGENCY_TOOLKIT)
            snprintf(message, MAX_LINE_LEN, "Collected Emergency Toolkit (\\); Energy +%d, used immediately.",energy - energyBefore);
        else if(itemSymbol==ENT_OBSERVATION_TOKEN){
            snprintf(message, MAX_LINE_LEN, "Collected Observation Token (&); Time +%d.",time - timeBefore);
        }
        else if(itemSymbol==ENT_MASTER_KEY && keyPoints){
            snprintf(message, MAX_LINE_LEN, "Collected Master Key (<); +%d score.", SCORE_KEY_COLLECT);
        }
        else if(itemSymbol==ENT_LIFT_PASS && passPoints){
            snprintf(message, MAX_LINE_LEN, "Collected Lift Pass; +%d score.", SCORE_LIFT_PASS);
        }
        else{
            snprintf(message, MAX_LINE_LEN, "Collected %s (%c); inventory %d/%d.",getEntityName(itemSymbol), itemSymbol,inventoryCount, MAX_INVENTORY_CAPACITY);
        setGameMessage(message);}
        return true;
    }

    bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                        int& energy, int& time, int& score,
                        char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                        bool objectives[NUM_OBJECTIVES]){
        if(inventory==nullptr || objectives==nullptr){
            setGameMessage("Cannot use an item right now.");
            return false;
        }

        if(itemSymbol==ENT_MEDICAL_KIT && currentFloor==4 && currentRoom==1 && !objectives[OBJ_PASSENGER_RESCUED] && hasItem(inventory, inventoryCount, ENT_MEDICAL_KIT)){
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
            objectives[OBJ_PASSENGER_RESCUED]=true;
            applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
            setGameMessage("Used Medical Kit (%); rescued passenger; +100 score.");
            return true;
        }

        if(itemSymbol==ENT_CAT_CARRIER && currentFloor==3 && currentRoom==3 &&
            !objectives[OBJ_CAT_SECURED] && hasItem(inventory, inventoryCount, ENT_CAT_CARRIER)){
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);
            objectives[OBJ_CAT_SECURED]=true;
            applyScoreDelta(score, SCORE_SECURE_CAT);
            setGameMessage("Used Cat Carrier (@); secured cat; +100 score.");
            return true;
        }

        if(itemSymbol != ENT_FUSE || currentFloor != 3 || currentRoom != 4 ||objectives[OBJ_FUSE_INSTALLED] || !hasItem(inventory, inventoryCount, ENT_FUSE)){
            if(itemSymbol==ENT_EMERGENCY_TOOLKIT)
                setGameMessage("The Emergency Toolkit restores energy immediately when collected.");
            else if(itemSymbol==ENT_MEDICAL_KIT)
                setGameMessage("Use the Medical Kit in F4-R1 while the passenger needs help.");
            else if(itemSymbol==ENT_CAT_CARRIER)
                setGameMessage("Use the Cat Carrier in F3-R3 to secure the cat.");
            else
                setGameMessage("Use the Fuse at the Control Panel in F3-R4.");
            return false;
        }

        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        if(!installFuseControlPanel(inventory, inventoryCount, objectives, score)){
            return false;
        }
        if(objectives[OBJ_LIFT_PASS]) objectives[OBJ_LIFT2_ACTIVE]=true;
        setGameMessage(objectives[OBJ_LIFT2_ACTIVE]? "Installed Fuse (*); +20 score. Lift 2 is operational.": "Installed Fuse (*); +20 score. Find the Lift Pass to activate Lift 2.");
        return true;
    }

    bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                    bool objectives[NUM_OBJECTIVES], int& score,
                                    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                    int& entityCount){
        if(code==nullptr || objectives==nullptr || roomEntities==nullptr || currentFloor != 5 || currentRoom != 1 || objectives[OBJ_CABINET_UNLOCKED] || !verifyCabinetCode(code, objectives)){
            setGameMessage("Cabinet is in F5-R1; enter 427 after finding every clue.");
            return false;
        }

        objectives[OBJ_CABINET_UNLOCKED]=true;
        objectives[OBJ_TRAIN_KEY]=true;
        applyScoreDelta(score, SCORE_CABINET_UNLOCK+SCORE_TRAIN_KEY);
        removeRoomItem(roomEntities, currentFloor, currentRoom, entityCount, ENT_CABINET_TRAIN_KEY);
        setGameMessage("Cabinet unlocked with code 427. Train Key acquired; +40 score.");
        return true;
    }

    bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]){
        return objectives==nullptr || energy <= 0 || time <= 0 || objectives[OBJ_MISSION_WON];
    }

    static int splitWords(char* line, char* words[], int maxWords){
        int count=0;
        int i=0;
        while(line[i]!='\0' && count < maxWords){
            while (line[i]==' ' || line[i]=='\t') i++;
            if(line[i]=='\0'){
                break;
            }
            words[count++]=&line[i];
            while(line[i] != '\0' && line[i]!=' ' && line[i] != '\t')
                i++;
            if(line[i] != '\0') line[i++]='\0';
        }
        return count;
    }



    static void printGameSummary(int score, int energy, int time,const bool objectives[NUM_OBJECTIVES], bool finalStateSaved){
        const char* result="INCOMPLETE";
        if(objectives[OBJ_MISSION_WON]){
            result="VICTORY";
        }else if(objectives[OBJ_MISSION_FAILED] || energy <= 0 || time <= 0){
            result="DEFEAT";
        }

        int completed=0;
        for (int i=0; i <= OBJ_TRAIN_PREPARED; i++){
            if(objectives[i]) completed++;
        }

        cout<<"\n===== GAME SUMMARY =====\n";
        cout<<"Result: "<<result<<"\n";
        cout<<"Final score: "<<score<<"\n";
        cout<<"Remaining energy: "<<energy<<"\n";
        cout<<"Remaining time: " <<time<<"\n";
        cout<<"Objectives completed: "<<completed<<" / "<<(OBJ_TRAIN_PREPARED+1)<<"\n";
        cout<<"Final state saved: "<<(finalStateSaved ? "yes" : "no") <<"\n";
    }

    void runSimulation(int& playerFloor, int& playerRoom,
                    int& energy, int& time, int& score,
                    char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                    bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){
        if(inventory==nullptr || objectives==nullptr || horizontalConn==nullptr ||roomEntities==nullptr || entityCounts==nullptr || !validRoom(playerFloor, playerRoom)){
            return;
        }

        freeActionLog();
        char line[128];
        bool running=true;
        while(running && !checkEndConditions(energy, time, objectives)){
            clearScreen();
            renderScreen(playerFloor, playerRoom, energy, time, score,inventory, inventoryCount, emergencyTripsLeft,roomEntities, entityCounts, gameMessage,objectives[OBJ_LIFT2_ACTIVE], true);

            if(!cin.getline(line, sizeof(line))){
                if(cin.eof()){
                    setGameMessage("Input ended. Session incomplete.");
                    break;
                }
                cin.clear();
                cin.ignore(10000, '\n');
                setGameMessage("Command is too long. Try again.");
                logAction("INPUT TOO LONG", false, playerFloor, playerRoom, energy, time, score);
                continue;
            }

            char auditCommand[sizeof(line)];
            int commandLength=0;
            while(line[commandLength]!= '\0' && commandLength<(int)sizeof(auditCommand)-1){
                auditCommand[commandLength]=line[commandLength];
                commandLength++;
            }
            auditCommand[commandLength]='\0';

            char* words[4];
            int count=splitWords(line, words, 4);
            if(count==0) continue;

            bool accepted=false;
            if(stringEquals(words[0], "move") && count==3){
                int floorNo=0;
                int roomNo=0;
                if(parseIntValue(words[1], floorNo) && parseIntValue(words[2], roomNo)){
                    accepted=handleMoveCommand(floorNo, roomNo, playerFloor, playerRoom,
                                                energy, time, horizontalConn, inventory,
                                                inventoryCount, emergencyTripsLeft,
                                                objectives[OBJ_LIFT2_ACTIVE]);
                    }
                else 
                    setGameMessage("Usage: move <floor> <room>.");
            }else if(stringEquals(words[0], "inspect") && count==1){
                accepted=handleInspectCommand(playerFloor, playerRoom, energy, time,
                                                roomEntities, entityCounts[playerFloor - 1][playerRoom - 1],
                                                objectives, score);
            }else if(stringEquals(words[0], "collect") && count==2 && words[1][1]=='\0'){
                char symbol=words[1][0];
                accepted=handleCollectCommand(symbol, playerFloor, playerRoom, energy, time,
                                                score, roomEntities,
                                                entityCounts[playerFloor - 1][playerRoom - 1],
                                                inventory, inventoryCount, objectives);
                if(accepted && symbol==ENT_EMERGENCY_CARD){
                    emergencyTripsLeft=3;
                    setGameMessage("Collected Emergency Access Card ($); 3 emergency Lift 2 trips available.");
                }
            }else if(stringEquals(words[0], "use") && count==2 && words[1][1]=='\0'){
                char symbol=words[1][0];
                accepted=handleUseCommand(symbol, playerFloor, playerRoom, energy, time,
                                            score, inventory, inventoryCount, objectives);
                if(accepted && symbol==ENT_MEDICAL_KIT)
                    removeRoomItem(roomEntities, playerFloor, playerRoom,
                                entityCounts[playerFloor - 1][playerRoom - 1], ENT_PASSENGER);
                else if(accepted && symbol==ENT_CAT_CARRIER)
                    removeRoomItem(roomEntities, playerFloor, playerRoom,
                                entityCounts[playerFloor - 1][playerRoom - 1], ENT_CAT);
            }else if(stringEquals(words[0], "unlock") && count==2){
                accepted=handleUnlockCabinetCommand(words[1], playerFloor, playerRoom,
                                                    objectives, score, roomEntities,
                                                    entityCounts[playerFloor - 1][playerRoom - 1]);
                if(accepted){
                    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                }
            }else if(stringEquals(words[0], "board") && count==1){
                if(playerFloor==5 && playerRoom==2 && objectives[OBJ_TRAIN_KEY] &&
                    objectives[OBJ_PASSENGER_RESCUED] && objectives[OBJ_CAT_SECURED] && objectives[OBJ_FUSE_INSTALLED])
                {
                    if(!objectives[OBJ_TRAIN_PREPARED]){
                        objectives[OBJ_TRAIN_PREPARED]=true;
                        applyScoreDelta(score, SCORE_PREPARE_TRAIN);
                    }
                    objectives[OBJ_MISSION_WON]=true;
                    applyScoreDelta(score, SCORE_MISSION_VICTORY);
                    setGameMessage("You escaped on the train. Mission won!");
                    accepted=true;
                }
                else setGameMessage("At F5-R2, board after rescuing both and getting the Train Key.");
            }else if(stringEquals(words[0], "save") && count==1){
                accepted=saveGameStateToFile("out/savegame.txt", playerFloor, playerRoom,
                                            energy, time, score, inventory, inventoryCount,
                                            objectives, emergencyTripsLeft, roomEntities, entityCounts);
                setGameMessage(accepted ? "Game saved." : "Could not save the game.");
            }else if(stringEquals(words[0], "load") && count==1){
                accepted=loadGameStateFromFile("out/savegame.txt", playerFloor, playerRoom,
                                               energy, time, score, inventory, inventoryCount,
                                               objectives, emergencyTripsLeft, roomEntities, entityCounts);
                setGameMessage(accepted ? "Game loaded." : "Could not load the save file.");
            }else if(stringEquals(words[0], "goals") && count==1){
                clearScreen();
                renderObjectivesChecklist(objectives);
                cout << "\nPress Enter to return to the game." << flush;
                char pauseLine[128];
                if (!cin.getline(pauseLine, sizeof(pauseLine))){
                    if (cin.eof()){
                        cin.clear();
                        running = false;
                    }else{
                        cin.clear();
                        cin.ignore(10000, '\n');
                    }
                }
                setGameMessage("Objective checklist viewed.");
                accepted=true;
            }else if(stringEquals(words[0], "help") && count==1){
                setGameMessage("Use the commands listed in the COMMANDS section.");
                accepted=true;
            }else if(stringEquals(words[0], "quit") && count==1){
                setGameMessage("Session ended.");
                running=false;
                accepted=true;
            }
            else
                setGameMessage("Unknown command. Type help for command names.");

            if(energy <= 0 || time <= 0){
                objectives[OBJ_MISSION_FAILED]=true;
                setGameMessage(energy <= 0 ? "Energy exhausted. Mission failed." : "Time ran out. Mission failed.");
            }
            logAction(auditCommand, accepted, playerFloor, playerRoom, energy, time, score);
        }

        if(!objectives[OBJ_MISSION_WON] && (energy <= 0 || time <= 0)){
            objectives[OBJ_MISSION_FAILED]=true;
            setGameMessage(energy <= 0 ? "Energy exhausted. Mission failed." : "Time ran out. Mission failed.");
        }

        bool finalStateSaved=saveGameStateToFile("out/savegame.txt", playerFloor, playerRoom,
                                                energy, time, score, inventory, inventoryCount,
                                                objectives, emergencyTripsLeft, roomEntities, entityCounts);

        clearScreen();
        renderScreen(playerFloor, playerRoom, energy, time, score,
                    inventory, inventoryCount, emergencyTripsLeft,
                    roomEntities, entityCounts, gameMessage,
                    objectives[OBJ_LIFT2_ACTIVE], false);
        printGameSummary(score, energy, time, objectives, finalStateSaved);

        writeGameSummaryReport("out/game_summary.txt", score, energy, time,
                            objectives, objectives[OBJ_MISSION_WON]);
        freeActionLog();
    }
