#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>
#include <fstream>
#include <cstdio>
#include <cstring>
using namespace std;


static const int BOX_WIDTH = 70;  
static const int MAP_ART_LINES = 16; 
static const char* MAP_FILE = "data/building.txt";
static const char PLAYER_SYMBOL = 'P';  
static const bool PROMPT_INSIDE_BOX = true; 

static const char* ROOM_NAMES[NUM_FLOORS][ROOMS_PER_FLOOR] = {
    {"Entrance Lobby", "Reception", "Waiting Area", "Utility Room"},
    {"Lounge", "Archive", "Lab", "Meeting Room"},
    {"Stairwell Annex", "Security Vestibule", "Animal Room", "Control Room"},
    {"First Aid Station", "Medical Room", "Maintenance Corridor", "Office"},
    {"Security Room", "Train Boarding Platform", "Storage Room", "Observation Deck"}
};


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

static void printRepeat(char c, int n){
    for(int i=0;i<n;i++){
        cout<<c;
    }
}

static void printBorder(char fill){
    cout<<"+";
    printRepeat(fill,BOX_WIDTH);
    cout<<"+"<<endl;
}

static void printBoxLine(const char* text){
    cout<<"|";
    int len=0;
    while(text[len]!='\0' && len<BOX_WIDTH){
        cout<<text[len];
        len++;
    }
    printRepeat(' ',BOX_WIDTH-len);
    cout<<"|"<<endl;    
}

static void printBoxCentered(const char* text){
    int len=(int)strlen(text);
    int leftspace=(BOX_WIDTH-len)/2;
    if(leftspace<0){
        leftspace=0;
    }
    char line[MAX_LINE_LEN];
    int position=0;
    for(int i=0; i<leftspace && position<MAX_LINE_LEN-1;i++){
        line[position++]=' ';
    }
    for(int i=0; i<MAX_LINE_LEN-1 && text[i]!='\0';i++){
        line[position++]=text[i];
    }
    line[position]='\0';
    printBoxLine(line);
}

static void printMessageLines(const char* message){
    const int messageRows=3;
    int rowsPrinted=0;
    const char* next= (message == nullptr)? "" :message;

    while(rowsPrinted < messageRows){
        char line[BOX_WIDTH+1];
        int length= 0;
        line[0]='\0';

        while(*next==' '){
             next++;
        }
        while(*next!='\0' && *next !='\n'){
            int wordLength = 0;
            while(next[wordLength]!=  '\0' && next[wordLength]!=' ' &&  next[wordLength]!='\n'){
                wordLength++;
            }

            int needed = wordLength+((length > 0)? 1 : 0);
            if(length>0 && length+needed > BOX_WIDTH){
                break;
            } 
            if(length > 0){
                line[length++] = ' ';
            }
            for(int i=0; i <wordLength && length<BOX_WIDTH; i++){
                line[length++] = next[i];
            }
            next+=wordLength;
            while(*next == ' '){
                next++;
            }
            if (length >= BOX_WIDTH){
                break;
            }
        }

        line[length] = '\0';
        printBoxLine(line);
        rowsPrinted++;
        if (*next == '\n') next++;
    }
}

static char mapArt[MAP_ART_LINES][MAX_LINE_LEN];
static int mapArtCount = 0;
static bool mapArtTried = false;

static void loadMapBuildig(){
    mapArtTried=true;
    ifstream file(MAP_FILE);
    if(!file){
        return;
    }
    char line[MAX_LINE_LEN];
    bool collectstart=false;
    while(mapArtCount<MAP_ART_LINES && file.getline(line, MAX_LINE_LEN)){
        int length=(int)strlen(line);
        while(length>0 && (line[length-1]=='\r' || line[length-1]=='\n')){
            line[length-1]='\0';
            length--;
        }
        if(!collectstart){
            int k=0;
            while(line[k]==' '){
                k++;
            }
            if(line[k]=='+'){
                collectstart=true;
            }
        }
        if(collectstart){
            strcpy(mapArt[mapArtCount], line);
            mapArtCount++;
        }
    }

}

static int findLabelColumn(const char* line, int floor, int room){
    for (int i=0; line[i]!='\0'; i++){
        if(line[i]=='F' && line[i+1]=='0'+floor && line[i+2]=='-' && line[i+3]=='R' && line[i+4]=='0'+room) {
            return i;
        }
    }
    return -1;
}

static void overlayItems(char* itemsLine, int labelCol, bool isPlayer,const char* ents, int count){
    int len=(int)strlen(itemsLine);
    char left[MAX_ENTITIES_PER_ROOM];
    int leftCount=0;
    for(int i=0; i<count && i<MAX_ENTITIES_PER_ROOM; i++){
        left[leftCount++] = ents[i];
    }
    int first = labelCol-1;
    int last = labelCol+9;
    for(int c=first; c<=last&& c<len; c++){
        if(itemsLine[c]==' '){
            continue;
        }
        int found = -1;
        for(int k=0; k< leftCount; k++){
            if(left[k]==itemsLine[c]){
                found = k;
                break;
            }
        }
        if(found>=0){
            left[found]= left[leftCount-1]; 
            leftCount--;
        }else{
            itemsLine[c] = ' ';       
        }
    }
    if(isPlayer && first>=0 && first<len){
        itemsLine[first]= PLAYER_SYMBOL;
    }
}

void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft, bool lift2Operational) {
    char line[MAX_LINE_LEN];
//print the game outut here 
    printBorder('=');
    printBoxCentered("T H E   L A S T   T R A I N");
    printBorder('-');

    snprintf(line, MAX_LINE_LEN, " Score: %d | L2 Emergency Trips: %d | Energy: %d | Time: %d",score, emergencyTripsLeft, energy, time);
    printBoxLine(line);

    const char* roomName="Unknown";
    if(playerFloor>=1 && playerFloor<=NUM_FLOORS && playerRoom >= 1 && playerRoom <= ROOMS_PER_FLOOR) {
        roomName = ROOM_NAMES[playerFloor-1][playerRoom-1];
    }
    snprintf(line, MAX_LINE_LEN, " Location: F%d-R%d (%s)", playerFloor, playerRoom, roomName);
    printBoxLine(line);

    int pos=0;
    pos+=snprintf(line, MAX_LINE_LEN, " Inventory: ");
    if(inventoryCount <= 0) {
        pos+=snprintf(line + pos, MAX_LINE_LEN - pos, "(empty)");
    }
    for(int i=0; i<inventoryCount && i<MAX_INVENTORY_CAPACITY && pos<MAX_LINE_LEN-2; i++) {
        line[pos++] = inventory[i];
        line[pos++] = ' ';
        line[pos] = '\0';
    }
    printBoxLine(line);
    printBorder('-');   
}

void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount) {
    cout << "--- Room F" << floor << "-R" << room << " ---" << endl;
    if(floor<1 || floor>NUM_FLOORS || room<1 || room>ROOMS_PER_FLOOR) {
        cout<<"Unknown room."<<endl;
        return;
    }
    if(entityCount>MAX_ENTITIES_PER_ROOM){
        entityCount=MAX_ENTITIES_PER_ROOM;
    }
    if(entityCount==0){
        cout<<"Nothing here."<<endl;
        return;
    }
    for (int i = 0; i < entityCount; i++) {
        char symbol = roomEntities[floor - 1][room - 1][i];
        cout << "  " << symbol << " : " << getEntityName(symbol) << endl;
    }
}

void renderAsciiBuilding(int playerFloor, int playerRoom,const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){
    if(!mapArtTried){
        loadMapBuildig();
    }
    printBoxLine("");
    if(mapArtCount<MAP_ART_LINES){
        printBoxLine(" (map not found: check data/building.txt)");
    }else{
        printBoxLine(mapArt[0]);                                 
        for(int f=NUM_FLOORS; f>= 1; f--) {
            int labelIndex=1+(NUM_FLOORS-f)*3;    
            char labelLine[MAX_LINE_LEN]; //we make it so it upde our building as player move
            char itemsLine[MAX_LINE_LEN];
            strcpy(labelLine, mapArt[labelIndex]);
            strcpy(itemsLine, mapArt[labelIndex+1]);
            int labelLen=(int)strlen(labelLine);

            for(int r=1; r<=ROOMS_PER_FLOOR; r++) {
                int col=findLabelColumn(labelLine, f, r);
                if(col<1 || col+5>=labelLen){
                    continue;
                }
                bool isPlayer=(f==playerFloor && r==playerRoom);
                overlayItems(itemsLine, col, isPlayer,roomEntities[f - 1][r - 1], entityCounts[f - 1][r - 1]);
            }
            printBoxLine(labelLine);
            printBoxLine(itemsLine);
            printBoxLine(mapArt[labelIndex+2]);
        }
    }
    printBoxLine("");
    printBoxLine(" D = Ordinary door   W = Window");
    printBoxLine(" # = Solid wall");
    printBoxLine(" L = Locked door (requires Master Key)");
    printBoxLine(" S = Staircase");
    printBoxLine(" S1 = connecting F1-R1 and F2-R1   S2 = connecting F2-R1 and F3-R1");
    printBoxLine(" S3 = connecting F4-R1 and F5-R1");
    printBoxLine(" L1 = Lift 1 (Floors 1 and 2)   L2 = Lift 2 (Floors 2, 4 and 5)");
    printBorder('-');
}

void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES]) {
    printHeader("OBJECTIVES");
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        cout << (objectives[i] ? "[X] " : "[ ] ") << OBJECTIVE_NAMES[i] << endl;
    }
}

void renderObjectList(){
    printBoxLine(" OBJECTS");
    printBorder('-');
    printBoxLine("  < | Master Key  | ) | Energy Pack | \\ | Toolkit    | * | Fuse");
    printBoxLine("  @ | Cat Carrier | $ | Access Card | % | Med Kit    | ~ | Cat");
    printBoxLine(" 427| Clue digits | ! | Passenger   | & | Time Token | ; | Panel");
    printBoxLine("  ( | Lift Pass   | ^ | Cabinet");
    printBorder('-');
}

void renderCommandHelp(){
    printBoxLine(" COMMANDS");
    printBoxLine("  move <F> <R>   inspect   collect <sym>   use <sym>");
    printBoxLine("  unlock <code>   board   save   load   goals   help   quit");
    printBorder('-');
}

void renderScreen(int playerFloor, int playerRoom, int energy, int time, int score,const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,int emergencyTripsLeft,const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR],const char* message, bool lift2Operational, bool showPrompt){
    //the full rendering 
    renderDashboard(playerFloor, playerRoom, energy, time, score,inventory, inventoryCount, emergencyTripsLeft, lift2Operational);
    renderAsciiBuilding(playerFloor, playerRoom, roomEntities, entityCounts);
    renderObjectList();
    renderCommandHelp();
    printBoxLine(" Message:");
    printMessageLines(message);
    printBorder('-');
    if(showPrompt && PROMPT_INSIDE_BOX) {
        printBoxLine("Enter command $");
        printBorder('=');
        cout<<"\033[2A\r\033[16C"<<flush;
    }else if(showPrompt){
        printBorder('=');
        cout<<"Enter command $ "<<flush;
    }else{
        printBoxLine("Game ended. Summary follows below.");
        printBorder('=');
    }
}
