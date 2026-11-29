#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>
using namespace std;

// Modular simulation loop using primitive variables
void splitCommandLine(const char* raw, char verb[MAX_NAME_LEN], char param1[MAX_NAME_LEN],char param2[MAX_NAME_LEN]) {
    for(int i = 0; i < MAX_NAME_LEN; i++){
        verb[i] ='\0';
        param1[i] = '\0';
        param2[i] = '\0';}
    int pos=0;
    while(raw[pos]==' ' || raw[pos]=='\t')
        pos++;
    int w=0;
    while (raw[pos] != '\0' && raw[pos] != ' ' && raw[pos] != '\t' && (w < (MAX_NAME_LEN - 1))){
        char c = raw[pos];
        if (c >= 'A' && c <= 'Z') {
            c = c + 32; }
        verb[w]=c;
        w++;
        pos++; }
    while(raw[pos] == ' ' || raw[pos] == '\t') {
        pos++; }
    w = 0;
    while (raw[pos] != '\0' && raw[pos] != ' ' && raw[pos] != '\t' && (w < (MAX_NAME_LEN - 1))){
        param1[w] = raw[pos];
        w++;
        pos++;}
    while(raw[pos] == ' ' || raw[pos] == '\t'){
        pos++;}
    w = 0;
    while(raw[pos] != '\0' && raw[pos] != ' ' && raw[pos] != '\t' && (w < (MAX_NAME_LEN - 1))){
        param2[w] = raw[pos];
        w++;
        pos++;}
}
bool hasRoomObject(const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int count, int floor, int room, char target){
                for(int i = 0; i < count && i < MAX_ENTITIES_PER_ROOM; i++){
                    if(roomEntities[floor][room][i] == target){
                        return true;
                    }
                }
                return false;
                   }
bool eraseRoomObject(char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int &count, int floor, int room, char target){
        for(int i =0; i < count && i < MAX_ENTITIES_PER_ROOM; i++){
           if( roomEntities[floor][room][i] == target){
            for(int j = i; j < count - 1; j++){
                roomEntities[floor][room][j] = roomEntities[floor][room][j+1];
    }
            roomEntities[floor][room][count-1] = ENT_NONE;
            count-=1;
           return true;
        }
        }   
    return false;    
}
bool handleMoveCommand(int targetFloor, int targetRoom,
                       int& currentFloor, int& currentRoom,
                       int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational) {
    if (targetFloor < 1 || targetFloor > NUM_FLOORS || targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR) {
        cout << "Movement rejected. Destination F" << targetFloor << "-R" << targetRoom << " is outside the building."<<endl;
        return false; }
    if (targetFloor == currentFloor && targetRoom == currentRoom) {
        cout << "Movement rejected. Already standing in F" << currentFloor << "-R" << currentRoom <<endl;
        return false; }
    char link=CONN_NONE;
    if (!isDirectlyConnected(currentFloor,currentRoom,targetFloor,targetRoom,horizontalConn,link)) {
        if (link==CONN_SOLID_WALL) {
            cout << "Blocked. (solid wall between F4-R2 and F4-R3)" << endl; } 
        else {
            cout << "Movement rejected. F" << currentFloor << "-R" << currentRoom << " is not directly connected to F" << targetFloor << "-R" << targetRoom << endl; }
        return false; }
    if (link=='2' && !canUseLift2(currentFloor,targetFloor,lift2Operational,emergencyTripsLeft)) {
            cout << "Lift 2 inactive. (restore with fuse at F3-R4 or use emergency access card)" << endl;
            return false; }
    if (!canTraverse(targetFloor,targetRoom,link,inventory,inventoryCount,emergencyTripsLeft,lift2Operational)) {
        if (link==CONN_LOCKED_DOOR) {
            cout << "Door locked. (master key required to go from F3-R1 to F3-R2)" << endl; } 
        else {
            cout << "Lift 2 locked. (lift pass or emergency card with remaining trips is required)" << endl; }
        return false; }
    switch (link) {
        case '2': {
            bool ready = lift2Operational && hasItem(inventory,inventoryCount,ENT_LIFT_PASS);
            if (!ready) {
                emergencyTripsLeft = emergencyTripsLeft-1;
                cout << "(Lift 2 Emergency) You used an emergency trip. (" << emergencyTripsLeft << " left)" << endl; }
            else {
                cout << "(Lift 2) Travelling to floor " << targetFloor << endl; }
            applyResourceDelta(energy,time,COST_MOVE_LIFT_ENERGY,COST_MOVE_LIFT_TIME);
            break; }
        case '1':
            cout << "(Lift 1) Travelling to F" << targetFloor << "-R" << targetRoom << endl;
            applyResourceDelta(energy,time,COST_MOVE_LIFT_ENERGY,COST_MOVE_LIFT_TIME);
            break;
        case CONN_WINDOW:
            cout << "(Window) Climbing through window to F" << targetFloor << "-R" << targetRoom << endl;
            applyResourceDelta(energy, time, COST_MOVE_WINDOW_ENERGY, COST_MOVE_WINDOW_TIME);
            break;
        default:
            cout << "Ordinary movement. Entered F" << targetFloor << "-R" << targetRoom << endl;
            applyResourceDelta(energy,time,COST_MOVE_ORDINARY_ENERGY,COST_MOVE_ORDINARY_TIME);
            break; }
    currentFloor = targetFloor;
    currentRoom  = targetRoom;
    return true;
            }
bool handleInspectCommand(int currentFloor, int currentRoom,
                          int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int& score) {
         if (currentFloor < 1 || currentFloor > NUM_FLOORS || currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR){
        return false;
    }
    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
    renderRoomDetails(currentFloor, currentRoom, roomEntities, entityCount);
    int floor = currentFloor - 1;
    int room = currentRoom - 1;
    if (hasRoomObject(roomEntities, entityCount, floor, room, ENT_CLUE_4) && !objectives[OBJ_CLUE_4]){
        objectives[OBJ_CLUE_4] = true;
        applyScoreDelta(score, SCORE_CLUE_FOUND);
        cout << "Digit 4 found! (+10)" << endl;
}
    if (hasRoomObject(roomEntities, entityCount, floor, room, ENT_CLUE_2) && !objectives[OBJ_CLUE_2]){
        objectives[OBJ_CLUE_2] = true;
        applyScoreDelta(score, SCORE_CLUE_FOUND);
        cout << "Digit 2 found! (+10)" << endl;}
    if (hasRoomObject(roomEntities, entityCount, floor, room, ENT_CLUE_7) && !objectives[OBJ_CLUE_7]){
        objectives[OBJ_CLUE_7] = true;
        applyScoreDelta(score, SCORE_CLUE_FOUND);
        cout << "Digit 7 found! (+10)" <<endl;}

    return true;
}
bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES]){
    
                            int floor = currentFloor - 1;
                            int room = currentRoom - 1;
        if (itemSymbol == ENT_CABINET_TRAIN_KEY && objectives[OBJ_TRAIN_KEY]){
        cout << "You already have the train key." << endl;
        return false;
    }
    if (!hasRoomObject(roomEntities, entityCount, floor, room, itemSymbol)){
        cout << "Cannot collect Object '" << itemSymbol << "' because it is not in F" << currentFloor << "-R" << currentRoom << "." << endl;
        return false;
    }

    if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_CABINET_UNLOCKED]){
        cout << "Cabinet is locked. Find the clues and enter the code." << endl;
        return false;
    }
    if (itemSymbol == ENT_CLUE_4 || itemSymbol == ENT_CLUE_2 || itemSymbol == ENT_CLUE_7){
        eraseRoomObject(roomEntities, entityCount, floor, room, itemSymbol);
        applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
        if (itemSymbol == ENT_CLUE_4 && !objectives[OBJ_CLUE_4]){
            objectives[OBJ_CLUE_4] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
    } 
        else if (itemSymbol == ENT_CLUE_2 && !objectives[OBJ_CLUE_2]){
            objectives[OBJ_CLUE_2] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);}

        else if (itemSymbol == ENT_CLUE_7 && !objectives[OBJ_CLUE_7]){
            objectives[OBJ_CLUE_7] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);}
        cout << "Digit " << itemSymbol << " collected." <<endl;
        return true;}  

    if (itemSymbol == ENT_CAT){
        cout << "Cannot collect the cat, it needs the Cat Carrier (F5-R3) to be picked up with." <<endl;
        return false;
    }
    if(itemSymbol == ENT_CONTROL_PANEL){
        cout << "Get the fuse from (F3-R2)" << endl;
        return false;}
    if(itemSymbol == ENT_PASSENGER){
        cout << "Cannot collect the passenger, get the Medical kit  first(F4-R2)" << endl;
        return false;}
    if (itemSymbol == ENT_ENERGY_PACK || itemSymbol == ENT_EMERGENCY_TOOLKIT || itemSymbol == ENT_OBSERVATION_TOKEN){
        eraseRoomObject(roomEntities, entityCount, floor, room, itemSymbol);
        applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
        if (itemSymbol == ENT_EMERGENCY_TOOLKIT){
            applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
            cout << "Collected Emergency toolkit (+15 energy)" << endl;}
        else if(itemSymbol == ENT_ENERGY_PACK){
            applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
            cout << "Collected Energy pack (+25 energy)" << endl;}
        else{
            applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
            cout << "Collected Observation Token (+15 time)" << endl;
        }
        return true;}

    if (!addItem(inventory, inventoryCount, itemSymbol)){
        cout << "Inventory full." << endl;
        return false;
    }
    eraseRoomObject(roomEntities, entityCount, floor, room, itemSymbol);
    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);

    switch (itemSymbol){
        case ENT_CAT_CARRIER:
            objectives[OBJ_CAT_CARRIER] = true;
            cout << "Picked up Cat carrier" <<endl;
            break;
        case ENT_MASTER_KEY:
            if (!objectives[OBJ_MASTER_KEY]) {
                objectives[OBJ_MASTER_KEY] = true;
                applyScoreDelta(score, SCORE_KEY_COLLECT);
            }
            cout << "Picked up Master key (+10)" <<endl;
            break;
        case ENT_CABINET_TRAIN_KEY:
            if (!objectives[OBJ_TRAIN_KEY]) {
                objectives[OBJ_TRAIN_KEY] = true;
                applyScoreDelta(score, SCORE_TRAIN_KEY);
            }
            cout << "Picked up Train key" <<endl;
            break;
        case ENT_LIFT_PASS:
            if (!objectives[OBJ_LIFT_PASS]) {
                objectives[OBJ_LIFT_PASS] = true;
                applyScoreDelta(score, SCORE_LIFT_PASS);
            }
            cout << "Picked Up Lift pass  (+20)" <<endl;
            break;
        case ENT_FUSE:
            objectives[OBJ_FUSE_COLLECTED] = true;
            cout << "Picked up Fuse" <<endl;
            break;
        default:
            cout << "Picked up " << getEntityName(itemSymbol) << " (" << itemSymbol << ")"<<endl;
            break;
    }
    return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES]) {
    switch (itemSymbol) {
        case ENT_MEDICAL_KIT:
            if (currentFloor != 4 || currentRoom != 1 || objectives[OBJ_PASSENGER_RESCUED]) {
                cout << "Medical kit can only be used in F4R1 on the Injured passenger." << endl;
                return false;
            }
            if (!removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT)) {
                cout << "You do not have the Medical kit" << endl;
                return false;
            }
            objectives[OBJ_PASSENGER_RESCUED] = true;
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
            cout << "Injured passenger rescued! (+100)" << endl;
            return true;


        case ENT_CAT_CARRIER:
            if (currentFloor != 3 || currentRoom != 3 || objectives[OBJ_CAT_SECURED]) {
                cout << "Cat Carrier can only be used in F3 R3 on the cat." << endl;
                return false;
            }
            if (!removeItem(inventory, inventoryCount, ENT_CAT_CARRIER)) {
                cout << "You do not have the Cat carrier." << endl;
                return false;
            }
            objectives[OBJ_CAT_SECURED] = true;
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            applyScoreDelta(score, SCORE_SECURE_CAT);
            cout << "Cat rescued!" << endl;
            return true;

        case ENT_FUSE:
            if (currentFloor != 3 || currentRoom != 4){
                cout << "Fuse can only be installed in F3 R4." << endl;
                return false;
            }
            if (!installFuseControlPanel(inventory, inventoryCount, objectives, score)){
                cout << "Fuse unavailable." << endl;
                return false;
            }
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            cout << "Fuse instalation successful! Lift 2 activated (+20)" << endl;
            return true;    

        case ENT_CABINET_TRAIN_KEY:
            if (!hasItem(inventory, inventoryCount, ENT_CABINET_TRAIN_KEY) && !objectives[OBJ_TRAIN_KEY]){
                cout << "You do not have the Train key." << endl;
                return false;}

            if (currentFloor != 5 || currentRoom != 2){
                cout << "Train key can only be used at F5-R2 in the boarding station." << endl;
                return false;
 }
            if (!objectives[OBJ_PASSENGER_RESCUED]){
                cout << "You must rescue the passenger before leaving!" << endl;
                return false;}
            removeItem(inventory, inventoryCount, ENT_CABINET_TRAIN_KEY);
            objectives[OBJ_TRAIN_PREPARED] = true;
            objectives[OBJ_MISSION_WON] = true;
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            applyScoreDelta(score, SCORE_PREPARE_TRAIN + SCORE_MISSION_VICTORY);
            cout << "Train boarded! You win :D! (+200)!" << endl;
            return true;
        default:
            cout << "Item '" << itemSymbol << "' cannot be used directly here." << endl;
            return false;
    }
}

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount){
                        
    if(currentFloor != 5 || currentRoom != 1){
        cout << "Security cabinet is in F5-R1." << endl;
        return false;
    }
    if (objectives[OBJ_CABINET_UNLOCKED]){
        cout << "Security cabinet is already open." << endl;
        return false;
    }
    if (!verifyCabinetCode(code, objectives)){
        cout << "You have not collected  all the clues, or entered the wrong PIN code." << endl;
        return false;
    }
    objectives[OBJ_CABINET_UNLOCKED] = true;
    objectives[OBJ_TRAIN_KEY] = true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK + SCORE_TRAIN_KEY);
    eraseRoomObject(roomEntities, entityCount, 4, 0, ENT_CABINET_TRAIN_KEY);

    cout << "Correct code, Cabinet unlocked! (+30) and Train key acquired (+10)." << endl;
    return true;
}
bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {
    if (objectives[OBJ_MISSION_WON] || objectives[OBJ_MISSION_FAILED]) {
        return true; }
    return (energy <= 0 || time <= 0); 
}
void commandsList() {
    cout << "Commands:" << endl;
    cout << "help: show this list of commands" << endl;
    cout << "start (floor) (room): choose starting room (e.g. start 1 2)" << endl;
    cout << "move (floor) (room): move to a connected room (e.g. move 2 3)" << endl;
    cout << "inspect: inspect the current room" << endl;
    cout << "collect (item): collect item in current room (e.g. collect $)" << endl;
    cout << "use (item): use an item from your inventory (e.g. use <)" << endl;
    cout << "unlock (code): unlock a cabinet with a code (e.g. unlock 427)" << endl;
    cout << "status: show your current status (energy,time,score)" << endl;
    cout << "map: show the building map" << endl;
    cout << "load: load a saved game state from a file" << endl;
    cout << "save: save the current game state to a file" << endl;
    cout << "quit/exit: exit the simulation and generate summary" << endl;
}

void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    commandsList();
    renderAsciiBuilding(playerFloor,playerRoom,horizontalConn,roomEntities,entityCounts);
    renderDashboard(playerFloor,playerRoom,energy,time,score,inventory,inventoryCount,emergencyTripsLeft);
    const char* gameSummary = "./out/game_summary.txt";
    const char* saveGame = "./out/savegame.txt";
    bool started = 0;
    char command[MAX_LINE_LEN];
    while (!checkEndConditions(energy,time,objectives)) {
        cout << endl;
        cout << "F" << playerFloor<< "-R" << playerRoom<< endl;
        cout << "E=" << energy << " T=" << time << " Points=" << score << endl;
        if (!cin.getline(command,MAX_LINE_LEN)) {
            break; }
        trimWhitespace(command);
        if (command[0] == '\0'){
            continue;
        }
        char verb[MAX_NAME_LEN];
        char param1[MAX_NAME_LEN];
        char param2[MAX_NAME_LEN];
        splitCommandLine(command, verb, param1, param2);
        if (stringEquals(verb,"quit") || stringEquals(verb,"exit")) {
            cout << "Terminating simulation session." << endl;
            break; }
        else if (stringEquals(verb,"help")) {
            commandsList(); }
        else if (stringEquals(verb,"map")) {
            renderAsciiBuilding(playerFloor,playerRoom,horizontalConn,roomEntities,entityCounts); }
        else if (stringEquals(verb,"status")) {
            renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, emergencyTripsLeft);
            renderObjectivesChecklist(objectives); }
        else if (stringEquals(verb,"start")) {
            if (started) {
                cout << "Error. Cannot change start room after beginning." << endl;
                continue; }
            int sf = textToInt(param1), sr = textToInt(param2);
            if (validateStartingRoom(sf,sr,horizontalConn)) {
                playerFloor = sf;
                playerRoom  = sr;
                cout << "Spawned. Starting from F" << playerFloor << "-R" << playerRoom << endl; }
            else {
                cout << "Error. Invalid starting room." << endl; } }
        else if (stringEquals(verb,"move")) {
            int tf = textToInt(param1),tr = textToInt(param2);
            if (handleMoveCommand(tf,tr,playerFloor,playerRoom,energy,time,horizontalConn,inventory,inventoryCount,emergencyTripsLeft,objectives[OBJ_LIFT2_ACTIVE])) {
                started = 1; } }
        else if (stringEquals(verb,"inspect")) {
            int fl = playerFloor-1, rm = playerRoom-1;
            if (handleInspectCommand(playerFloor, playerRoom, energy, time,roomEntities,entityCounts[fl][rm],objectives,score)) {
                started = 1; } }
        else if (stringEquals(verb, "collect")) {
            if (param1[0] == '\0') {
                cout << "Usage. collect <symbol>" << endl;;
                continue; }
            char sym = param1[0];
            int fl = playerFloor-1, rm = playerRoom-1;
            if (handleCollectCommand(sym, playerFloor, playerRoom, energy, time, score,roomEntities,entityCounts[fl][rm],inventory,inventoryCount,objectives)) {
                started = 1;
                if (sym == ENT_EMERGENCY_CARD) {
                    emergencyTripsLeft = 3; } }
                }
        else if (stringEquals(verb,"use")) {
            if (param1[0] == '\0') {
                cout << "Usage. use <symbol>" << endl;
                continue; }
            char sym = param1[0];
            int fl = playerFloor-1, rm = playerRoom-1;
            if (handleUseCommand(sym,playerFloor,playerRoom,energy,time,score,inventory,inventoryCount,objectives)) {
                started = 1;
                if (sym == ENT_MEDICAL_KIT && objectives[OBJ_PASSENGER_RESCUED]) {
                    eraseRoomObject(roomEntities, entityCounts[fl][rm], fl, rm, ENT_PASSENGER); }
                else if (sym == ENT_CAT_CARRIER && objectives[OBJ_CAT_SECURED]) {
                    eraseRoomObject(roomEntities, entityCounts[fl][rm], fl, rm, ENT_CAT); }
            } }
        else if (stringEquals(verb,"unlock")) {
            int fl = playerFloor-1, rm = playerRoom-1;
            if (handleUnlockCabinetCommand(param1,playerFloor,playerRoom,objectives,score,roomEntities,entityCounts[fl][rm])) {
                started = 1;
                applyResourceDelta(energy,time,COST_ITEM_USE_ENERGY,COST_ITEM_USE_TIME);
                if (!hasItem(inventory,inventoryCount,ENT_CABINET_TRAIN_KEY)) {
                    addItem(inventory, inventoryCount, ENT_CABINET_TRAIN_KEY); }
            } }
        else if (stringEquals(verb,"save")) {
            if (saveGameStateToFile(saveGame,playerFloor,playerRoom,energy,time,score,inventory,inventoryCount,objectives,emergencyTripsLeft,roomEntities,entityCounts)) {
                cout << "Saved. Written to " << saveGame << endl; } 
            }
        else if (stringEquals(verb,"load")) {
            if (loadGameStateFromFile(saveGame,playerFloor,playerRoom,energy,time,score,inventory,inventoryCount,objectives,emergencyTripsLeft,roomEntities,entityCounts)) {
                started = 1;
                cout << "Loaded. Restored from " << saveGame << endl; }
        } 
        else {
            cout << "Unknown Command. Try typing 'help' for valid commands." << endl; }
        if (!objectives[OBJ_MISSION_WON] && (energy <= 0 || time <= 0)) {
            objectives[OBJ_MISSION_FAILED] = 1;
            cout << endl;
            cout << "!!MISSION FAILED!! Energy or Time depleted before train departure :(" << endl; }
    }
    renderDashboard(playerFloor,playerRoom,energy,time,score,inventory,inventoryCount,emergencyTripsLeft);
    renderObjectivesChecklist(objectives);
    writeGameSummaryReport(gameSummary,score,energy,time,objectives,objectives[OBJ_MISSION_WON]);
    cout << "Summary Saved. Final report written to " << gameSummary << endl;
}