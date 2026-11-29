#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include <iostream>
#include <fstream>
using namespace std;

// Modular simulation loop using primitive variables

// File paths (relative to the project folder)
const char SAVE_FILE[]    = "./out/savegame.txt";
const char SUMMARY_FILE[] = "./out/game_summary.txt";

// Command buffer sizes and session history capacity
const int MAX_WORD_LEN      = 32;
const int MAX_HISTORY_LINES = 500;
const int HISTORY_COLUMNS   = 4;   // accepted(1/0), energy, time, score after the command

// =====================================================================
// Small text helpers
// =====================================================================

// Turns every capital letter into a small letter, in place
void toLowerCase(char* text) {
    if (text == nullptr) {
        return;
    }
    for (int i = 0; text[i] != '\0'; i++) {
        if (text[i] >= 'A' && text[i] <= 'Z') {
            text[i] = text[i] - 'A' + 'a';
        }
    }
}

// Copies at most maxLen-1 characters of source into dest and always ends dest with '\0'
void copyText(char dest[], const char* source, int maxLen) {
    int i = 0;
    if (source != nullptr) {
        while (source[i] != '\0' && i < maxLen - 1) {
            dest[i] = source[i];
            i++;
        }
    }
    dest[i] = '\0';
}

// Splits "collect fuse" into command = "collect" and argument = "fuse"
void splitCommand(const char* line, char command[], char argument[]) {
    int i = 0;
    int c = 0;
    while (line[i] == ' ' || line[i] == '\t') {           // skip leading spaces
        i++;
    }
    while (line[i] != '\0' && line[i] != ' ' && line[i] != '\t') {
        if (c < MAX_WORD_LEN - 1) {
            command[c] = line[i];
            c++;
        }
        i++;
    }
    command[c] = '\0';

    while (line[i] == ' ' || line[i] == '\t') {           // skip spaces before argument
        i++;
    }
    copyText(argument, &line[i], MAX_LINE_LEN);           // the rest is the argument
    trimWhitespace(argument);
}

// Converts a room code such as "F3-R2" (any letter case) into floor 3 and room 2
bool parseRoomCode(const char* text, int& floor, int& room) {
    if (text == nullptr) {
        return false;
    }
    // Expected exactly 5 characters: F <digit> - R <digit>
    int length = 0;
    while (text[length] != '\0') {
        length++;
    }
    if (length != 5) {
        return false;
    }
    bool shapeOk = (text[0] == 'F' || text[0] == 'f') &&
                   (text[1] >= '0' && text[1] <= '9') &&
                   (text[2] == '-') &&
                   (text[3] == 'R' || text[3] == 'r') &&
                   (text[4] >= '0' && text[4] <= '9');
    if (!shapeOk) {
        return false;
    }
    int f = text[1] - '0';
    int r = text[4] - '0';
    if (!isValidRoom(f, r)) {
        return false;
    }
    floor = f;
    room = r;
    return true;
}

// Prints a room as "F3-R2"
void printRoomCode(int floor, int room) {
    cout << "F" << floor << "-R" << room;
}

// Readable name of a connection type, for messages
const char* connectionName(char connType) {
    if (connType == CONN_DOOR)        return "door";
    if (connType == CONN_LOCKED_DOOR) return "unlocked door";
    if (connType == CONN_WINDOW)      return "window";
    if (connType == CONN_STAIRS)      return "staircase";
    if (connType == CONN_LIFT1)       return "Lift 1";
    if (connType == CONN_LIFT2)       return "Lift 2";
    return "passage";
}

// Turns the player's argument into an item symbol.
// Accepts the symbol itself ("*") or a word ("fuse"). Returns ENT_NONE if unknown.
char symbolFromArgument(const char* argument) {
    if (argument == nullptr || argument[0] == '\0') {
        return ENT_NONE;
    }
    if (argument[1] == '\0') {                               // a single character
        return argument[0];
    }
    char word[MAX_WORD_LEN];
    copyText(word, argument, MAX_WORD_LEN);
    toLowerCase(word);

    if (stringEquals(word, "key") || stringEquals(word, "masterkey"))   return ENT_MASTER_KEY;
    if (stringEquals(word, "pack") || stringEquals(word, "energy"))     return ENT_ENERGY_PACK;
    if (stringEquals(word, "toolkit"))                                   return ENT_EMERGENCY_TOOLKIT;
    if (stringEquals(word, "fuse"))                                      return ENT_FUSE;
    if (stringEquals(word, "pass") || stringEquals(word, "liftpass"))   return ENT_LIFT_PASS;
    if (stringEquals(word, "kit") || stringEquals(word, "medkit"))      return ENT_MEDICAL_KIT;
    if (stringEquals(word, "card"))                                      return ENT_EMERGENCY_CARD;
    if (stringEquals(word, "carrier"))                                   return ENT_CAT_CARRIER;
    if (stringEquals(word, "token"))                                     return ENT_OBSERVATION_TOKEN;
    if (stringEquals(word, "trainkey") || stringEquals(word, "train"))  return ENT_CABINET_TRAIN_KEY;
    return ENT_NONE;
}

// =====================================================================
// Room entity helpers (roomEntities is a 3D char array: floor x room x slot)
// =====================================================================

bool roomHasEntity(const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int floor, int room, int entityCount, char symbol) {
    for (int k = 0; k < entityCount && k < MAX_ENTITIES_PER_ROOM; k++) {
        if (roomEntities[floor - 1][room - 1][k] == symbol) {
            return true;
        }
    }
    return false;
}

// Removes one copy of 'symbol' from a room and shifts the remaining entities left
bool removeEntityFromRoom(char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int floor, int room, int& entityCount, char symbol) {
    int position = -1;
    for (int k = 0; k < entityCount && k < MAX_ENTITIES_PER_ROOM; k++) {
        if (roomEntities[floor - 1][room - 1][k] == symbol) {
            position = k;
            break;
        }
    }
    if (position == -1) {
        return false;
    }
    for (int k = position; k < entityCount - 1; k++) {
        roomEntities[floor - 1][room - 1][k] = roomEntities[floor - 1][room - 1][k + 1];
    }
    entityCount--;
    roomEntities[floor - 1][room - 1][entityCount] = ENT_NONE;
    return true;
}

// Fixed things that can never be picked up
bool isFixedEntity(char symbol) {
    return (symbol == ENT_CONTROL_PANEL || symbol == ENT_CABINET_TRAIN_KEY ||
            symbol == ENT_PASSENGER     || symbol == ENT_CAT);
}

// Returns the objective index of a clue digit, or -1 if the symbol is not a clue
int clueObjectiveIndex(char symbol) {
    if (symbol == ENT_CLUE_4) return OBJ_CLUE_4;
    if (symbol == ENT_CLUE_2) return OBJ_CLUE_2;
    if (symbol == ENT_CLUE_7) return OBJ_CLUE_7;
    return -1;
}

// Items that are consumed on pickup instead of going into the inventory
bool isInstantBonus(char symbol) {
    return (symbol == ENT_ENERGY_PACK || symbol == ENT_EMERGENCY_TOOLKIT ||
            symbol == ENT_OBSERVATION_TOKEN);
}

// =====================================================================
// Session history (dynamic 2D arrays, freed at the end of the game)
// =====================================================================

// Stores one command and the resources after it
void recordHistory(char** historyText, int** historyStats, int& historyCount,
                   const char* line, bool accepted, int energy, int time, int score) {
    if (historyCount >= MAX_HISTORY_LINES) {
        return;                                  // history full: keep playing, stop logging
    }
    historyText[historyCount] = new char[MAX_LINE_LEN];
    copyText(historyText[historyCount], line, MAX_LINE_LEN);

    historyStats[historyCount] = new int[HISTORY_COLUMNS];
    historyStats[historyCount][0] = accepted ? 1 : 0;
    historyStats[historyCount][1] = energy;
    historyStats[historyCount][2] = time;
    historyStats[historyCount][3] = score;
    historyCount++;
}

// Adds the session audit to the end of the summary file
bool appendSessionAudit(const char* filename, char** historyText, int** historyStats,
                        int historyCount) {
    ofstream out(filename, ios::app);
    if (!out) {
        return false;                            // e.g. the out folder does not exist
    }
    out << "\n=== SESSION AUDIT (" << historyCount << " commands) ===\n";
    for (int i = 0; i < historyCount; i++) {
        out << (i + 1) << ". " << historyText[i]
            << (historyStats[i][0] == 1 ? "  -> OK" : "  -> REJECTED")
            << "  | Energy=" << historyStats[i][1]
            << " Time=" << historyStats[i][2]
            << " Score=" << historyStats[i][3] << "\n";
    }
    out.close();
    return true;
}

// Releases every line, then the arrays of pointers themselves
void freeHistory(char** historyText, int** historyStats, int historyCount) {
    for (int i = 0; i < historyCount; i++) {
        delete[] historyText[i];
        delete[] historyStats[i];
    }
    delete[] historyText;
    delete[] historyStats;
}

void printHelp() {
    cout << "\nCommands:\n"
         << "  move F#-R#        travel to a directly connected room (e.g. move F2-R1)\n"
         << "  inspect           search the current room (reveals clue digits)\n"
         << "  collect <item>    pick up an item: symbol or word (key, fuse, pass, kit,\n"
         << "                    card, carrier, pack, toolkit, token)\n"
         << "  use <item>        use an item here (fuse, kit, carrier)\n"
         << "  unlock <code>     open the cabinet in F5-R1\n"
         << "  board             prepare and board the train in F5-R2\n"
         << "  look | map | objectives | status | save | load | help | quit\n"
         << "Rejected actions cost no Energy or Time.\n\n";
}

// =====================================================================
// Command handlers
// =====================================================================

bool handleMoveCommand(int targetFloor, int targetRoom,
                       int& currentFloor, int& currentRoom,
                       int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational) {
    if (!isValidRoom(targetFloor, targetRoom)) {
        cout << "There is no such room.\n";
        return false;
    }

    char connType = CONN_NONE;
    if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom,
                             horizontalConn, connType)) {
        if (connType == CONN_SOLID_WALL) {
            cout << "A solid wall blocks the way.\n";
        }
        else {
            cout << "There is no direct passage from ";
            printRoomCode(currentFloor, currentRoom);
            cout << " to ";
            printRoomCode(targetFloor, targetRoom);
            cout << ".\n";
        }
        return false;
    }

    if (!canTraverse(targetFloor, targetRoom, connType, inventory, inventoryCount,
                     emergencyTripsLeft, lift2Operational)) {
        if (connType == CONN_LOCKED_DOOR) {
            cout << "The door is locked. You need the Master Key.\n";
        }
        else if (connType == CONN_LIFT2) {
            cout << "Lift 2 has no power. Install the Fuse and get the Lift Pass,\n"
                 << "or use the Emergency Access Card (3 emergency trips).\n";
        }
        else {
            cout << "You cannot go that way.\n";
        }
        return false;
    }

    // Lift floor rules (double check with the switches module)
    if (connType == CONN_LIFT1 && !canUseLift1(currentFloor, targetFloor)) {
        cout << "Lift 1 only runs between Floors 1 and 2.\n";
        return false;
    }
    if (connType == CONN_LIFT2 &&
        !canUseLift2(currentFloor, targetFloor, lift2Operational, emergencyTripsLeft)) {
        cout << "Lift 2 cannot make that trip.\n";
        return false;
    }

    // The move is accepted: charge the cost, then move
    int deltaEnergy = 0;
    int deltaTime = 0;
    getMoveCost(connType, deltaEnergy, deltaTime);
    applyResourceDelta(energy, time, deltaEnergy, deltaTime);

    if (connType == CONN_LIFT2 && !lift2Operational) {
        emergencyTripsLeft--;
        cout << "Emergency trip used. Trips left: " << emergencyTripsLeft << "\n";
    }

    currentFloor = targetFloor;
    currentRoom = targetRoom;
    cout << "You travel by " << connectionName(connType) << " to ";
    printRoomCode(currentFloor, currentRoom);
    cout << ".  (Energy " << deltaEnergy << ", Time " << deltaTime << ")\n";
    return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom,
                          int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int& score) {
    if (!isValidRoom(currentFloor, currentRoom)) {
        return false;
    }
    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
    renderRoomDetails(currentFloor, currentRoom, roomEntities, entityCount);

    for (int k = 0; k < entityCount && k < MAX_ENTITIES_PER_ROOM; k++) {
        char symbol = roomEntities[currentFloor - 1][currentRoom - 1][k];
        int clueIndex = clueObjectiveIndex(symbol);
        if (clueIndex != -1 && !objectives[clueIndex]) {
            objectives[clueIndex] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "You discovered clue digit " << symbol << "! (+"
                 << SCORE_CLUE_FOUND << " points)\n";
        }
    }
    return true;
}

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES]) {
    if (itemSymbol == ENT_NONE) {
        cout << "Collect what? Type the item's symbol or name.\n";
        return false;
    }
    if (!roomHasEntity(roomEntities, currentFloor, currentRoom, entityCount, itemSymbol)) {
        cout << "That item is not in this room.\n";
        return false;
    }
    if (isFixedEntity(itemSymbol)) {
        if (itemSymbol == ENT_CONTROL_PANEL)          cout << "The Control Panel is fixed. Try: use fuse\n";
        else if (itemSymbol == ENT_CABINET_TRAIN_KEY) cout << "The cabinet is locked. Try: unlock <code>\n";
        else if (itemSymbol == ENT_PASSENGER)         cout << "The passenger needs treatment. Try: use kit\n";
        else                                          cout << "The cat needs a carrier. Try: use carrier\n";
        return false;
    }
    if (clueObjectiveIndex(itemSymbol) != -1) {
        cout << "Clue digits are recorded by inspecting the room.\n";
        return false;
    }
    bool goesToInventory = !isInstantBonus(itemSymbol);
    if (goesToInventory && inventoryCount >= MAX_INVENTORY_CAPACITY) {
        cout << "Your inventory is full.\n";
        return false;
    }

    // Accepted: pay the pickup cost and take the item out of the room
    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
    removeEntityFromRoom(roomEntities, currentFloor, currentRoom, entityCount, itemSymbol);

    if (itemSymbol == ENT_ENERGY_PACK) {
        applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
        cout << "Energy Pack used: +" << BONUS_ENERGY_PACK << " Energy.\n";
        return true;
    }
    if (itemSymbol == ENT_EMERGENCY_TOOLKIT) {
        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
        cout << "Emergency Toolkit used: +" << BONUS_EMERGENCY_TOOLKIT << " Energy.\n";
        return true;
    }
    if (itemSymbol == ENT_OBSERVATION_TOKEN) {
        applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
        cout << "Observation Token used: +" << BONUS_OBSERVATION_TOKEN << " Time.\n";
        return true;
    }

    addItem(inventory, inventoryCount, itemSymbol);
    cout << "Collected item '" << itemSymbol << "'.\n";

    if (itemSymbol == ENT_MASTER_KEY && !objectives[OBJ_MASTER_KEY]) {
        objectives[OBJ_MASTER_KEY] = true;
        applyScoreDelta(score, SCORE_KEY_COLLECT);
    }
    else if (itemSymbol == ENT_LIFT_PASS && !objectives[OBJ_LIFT_PASS]) {
        objectives[OBJ_LIFT_PASS] = true;
        applyScoreDelta(score, SCORE_LIFT_PASS);
        if (objectives[OBJ_FUSE_INSTALLED]) {          // Fuse was installed first
            objectives[OBJ_LIFT2_ACTIVE] = true;
            cout << "Lift 2 is now fully operational.\n";
        }
    }
    else if (itemSymbol == ENT_FUSE) {
        objectives[OBJ_FUSE_COLLECTED] = true;
    }
    else if (itemSymbol == ENT_CAT_CARRIER) {
        objectives[OBJ_CAT_CARRIER] = true;
    }
    return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES]) {
    // --- Fuse at the Control Panel (F3-R4) ---
    if (itemSymbol == ENT_FUSE) {
        if (!(currentFloor == 3 && currentRoom == 4)) {
            cout << "The Control Panel is in F3-R4.\n";
            return false;
        }
        if (!installFuseControlPanel(inventory, inventoryCount, objectives, score)) {
            cout << "You do not have the Fuse.\n";
            return false;
        }
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        cout << "Fuse installed at the Control Panel.\n";
        if (objectives[OBJ_LIFT2_ACTIVE]) {
            cout << "Lift 2 is now fully operational.\n";
        }
        return true;
    }

    // --- Medical Kit on the Passenger (F4-R1) ---
    if (itemSymbol == ENT_MEDICAL_KIT) {
        if (!hasItem(inventory, inventoryCount, ENT_MEDICAL_KIT)) {
            cout << "You do not have the Medical Kit.\n";
            return false;
        }
        if (!(currentFloor == 4 && currentRoom == 1) || objectives[OBJ_PASSENGER_RESCUED]) {
            cout << "There is no injured passenger here.\n";
            return false;
        }
        removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
        objectives[OBJ_PASSENGER_RESCUED] = true;
        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        cout << "You treat the passenger. Passenger rescued!\n";
        return true;
    }

    // --- Cat Carrier on the Cat (F3-R3) ---
    if (itemSymbol == ENT_CAT_CARRIER) {
        if (!hasItem(inventory, inventoryCount, ENT_CAT_CARRIER)) {
            cout << "You do not have the Cat Carrier.\n";
            return false;
        }
        if (!(currentFloor == 3 && currentRoom == 3) || objectives[OBJ_CAT_SECURED]) {
            cout << "There is no stranded cat here.\n";
            return false;
        }
        objectives[OBJ_CAT_SECURED] = true;
        applyScoreDelta(score, SCORE_SECURE_CAT);
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        cout << "The cat is safely in the carrier. Cat secured!\n";
        return true;
    }

    // --- Train Key at the platform (F5-R2) ---
    if (itemSymbol == ENT_CABINET_TRAIN_KEY) {
        if (!objectives[OBJ_TRAIN_KEY]) {
            cout << "You do not have the Train Key yet.\n";
            return false;
        }
        if (!(currentFloor == 5 && currentRoom == 2)) {
            cout << "The train is at the Boarding Platform, F5-R2.\n";
            return false;
        }
        // Boarding ends the game. Anyone not rescued by now is left behind,
        // and the Full Mission Victory bonus is lost.
        if (!objectives[OBJ_PASSENGER_RESCUED]) {
            cout << "Warning: the injured passenger is left behind.\n";
        }
        if (!objectives[OBJ_CAT_SECURED]) {
            cout << "Warning: the stranded cat is left behind.\n";
        }
        objectives[OBJ_TRAIN_PREPARED] = true;
        applyScoreDelta(score, SCORE_PREPARE_TRAIN);
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        cout << "The train is prepared. You board and the train departs!\n";
        return true;
    }

    // --- Items that work automatically ---
    if (itemSymbol == ENT_MASTER_KEY) {
        cout << "The Master Key is used automatically at the locked door.\n";
    }
    else if (itemSymbol == ENT_LIFT_PASS || itemSymbol == ENT_EMERGENCY_CARD) {
        cout << "That pass is used automatically when you ride Lift 2.\n";
    }
    else {
        cout << "You cannot use that here.\n";
    }
    return false;
}

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount) {
    if (!(currentFloor == 5 && currentRoom == 1)) {
        cout << "The cabinet is in the Security Room, F5-R1.\n";
        return false;
    }
    if (objectives[OBJ_CABINET_UNLOCKED]) {
        cout << "The cabinet is already open.\n";
        return false;
    }
    if (code == nullptr || code[0] == '\0') {
        cout << "Type: unlock <code>\n";
        return false;
    }
    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7]) {
        cout << "The keypad stays dark. Find all three clue digits first.\n";
        return false;
    }
    if (!verifyCabinetCode(code, objectives)) {
        cout << "Wrong code.\n";
        return false;
    }

    objectives[OBJ_CABINET_UNLOCKED] = true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    objectives[OBJ_TRAIN_KEY] = true;
    applyScoreDelta(score, SCORE_TRAIN_KEY);
    removeEntityFromRoom(roomEntities, currentFloor, currentRoom, entityCount,
                         ENT_CABINET_TRAIN_KEY);
    cout << "The cabinet opens. You take the Train Key!\n";
    return true;
}

// The game is over when Energy or Time runs out, or when the train is boarded
bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {
    if (objectives[OBJ_TRAIN_PREPARED]) {
        return true;
    }
    return (energy <= 0 || time <= 0);
}

// =====================================================================
// Main game loop
// =====================================================================

void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    // Dynamic history: an array of pointers, one new line per command
    char** historyText = new char*[MAX_HISTORY_LINES];
    int** historyStats = new int*[MAX_HISTORY_LINES];
    int historyCount = 0;

    char line[MAX_LINE_LEN];
    char command[MAX_WORD_LEN];
    char argument[MAX_LINE_LEN];
    bool running = true;
    bool gameOver = false;

    printHelp();
    renderRoomDetails(playerFloor, playerRoom, roomEntities,
                      entityCounts[playerFloor - 1][playerRoom - 1]);

    while (running) {
        renderDashboard(playerFloor, playerRoom, energy, time, score,
                        inventory, inventoryCount, emergencyTripsLeft);
        cout << "> ";

        if (!cin.getline(line, MAX_LINE_LEN)) {
            if (cin.eof()) {                         // no more input (e.g. end of a test file)
                cout << "\nInput ended. Leaving the game.\n";
                break;
            }
            cin.clear();                             // line too long: discard the rest
            cin.ignore(10000, '\n');
            cout << "That command is too long.\n";
            continue;
        }
        trimWhitespace(line);
        if (line[0] == '\0') {
            continue;
        }

        splitCommand(line, command, argument);
        toLowerCase(command);

        bool isAction = true;        // actions go into the history and can end the game
        bool accepted = false;
        int floorIdx = playerFloor - 1;
        int roomIdx = playerRoom - 1;

        if (stringEquals(command, "move") || stringEquals(command, "go")) {
            int targetFloor = 0;
            int targetRoom = 0;
            if (!parseRoomCode(argument, targetFloor, targetRoom)) {
                cout << "Type a room like: move F2-R1\n";
            }
            else {
                accepted = handleMoveCommand(targetFloor, targetRoom, playerFloor, playerRoom,
                                             energy, time, horizontalConn,
                                             inventory, inventoryCount, emergencyTripsLeft,
                                             objectives[OBJ_LIFT2_ACTIVE]);
                if (accepted) {
                    renderRoomDetails(playerFloor, playerRoom, roomEntities,
                                      entityCounts[playerFloor - 1][playerRoom - 1]);
                }
            }
        }
        else if (stringEquals(command, "inspect") || stringEquals(command, "search")) {
            accepted = handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities,
                                            entityCounts[floorIdx][roomIdx], objectives, score);
        }
        else if (stringEquals(command, "collect") || stringEquals(command, "take")) {
            char symbol = symbolFromArgument(argument);
            accepted = handleCollectCommand(symbol, playerFloor, playerRoom, energy, time, score,
                                            roomEntities, entityCounts[floorIdx][roomIdx],
                                            inventory, inventoryCount, objectives);
            if (accepted && symbol == ENT_EMERGENCY_CARD) {
                emergencyTripsLeft = 3;              // the card grants up to 3 emergency trips
                cout << "Emergency Access Card: 3 emergency trips on Lift 2.\n";
            }
        }
        else if (stringEquals(command, "use") || stringEquals(command, "board")) {
            char symbol = stringEquals(command, "board") ? ENT_CABINET_TRAIN_KEY
                                                         : symbolFromArgument(argument);
            accepted = handleUseCommand(symbol, playerFloor, playerRoom, energy, time, score,
                                        inventory, inventoryCount, objectives);
            if (accepted && symbol == ENT_MEDICAL_KIT) {   // the passenger leaves the room
                removeEntityFromRoom(roomEntities, playerFloor, playerRoom,
                                     entityCounts[floorIdx][roomIdx], ENT_PASSENGER);
            }
            if (accepted && symbol == ENT_CAT_CARRIER) {   // the cat is now in the carrier
                removeEntityFromRoom(roomEntities, playerFloor, playerRoom,
                                     entityCounts[floorIdx][roomIdx], ENT_CAT);
            }
        }
        else if (stringEquals(command, "unlock")) {
            accepted = handleUnlockCabinetCommand(argument, playerFloor, playerRoom, objectives,
                                                  score, roomEntities,
                                                  entityCounts[floorIdx][roomIdx]);
            if (accepted) {                          // using the keypad counts as an item use
                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            }
        }
        else {
            isAction = false;                        // free commands below
            if (stringEquals(command, "look")) {
                renderRoomDetails(playerFloor, playerRoom, roomEntities,
                                  entityCounts[floorIdx][roomIdx]);
            }
            else if (stringEquals(command, "map")) {
                renderAsciiBuilding(playerFloor, playerRoom);
            }
            else if (stringEquals(command, "objectives")) {
                renderObjectivesChecklist(objectives);
            }
            else if (stringEquals(command, "status")) {
                // the dashboard is drawn again at the top of the loop
            }
            else if (stringEquals(command, "help")) {
                printHelp();
            }
            else if (stringEquals(command, "save")) {
                if (saveGameStateToFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score,
                                        inventory, inventoryCount, objectives,
                                        emergencyTripsLeft, roomEntities, entityCounts)) {
                    cout << "Game saved to " << SAVE_FILE << "\n";
                }
                else {
                    cout << "Could not save the game. Does the out folder exist?\n";
                }
            }
            else if (stringEquals(command, "load")) {
                if (loadGameStateFromFile(SAVE_FILE, playerFloor, playerRoom, energy, time,
                                          score, inventory, inventoryCount, objectives,
                                          emergencyTripsLeft, roomEntities, entityCounts)) {
                    cout << "Saved game loaded.\n";
                    renderRoomDetails(playerFloor, playerRoom, roomEntities,
                                      entityCounts[playerFloor - 1][playerRoom - 1]);
                }
                else {
                    cout << "Could not load a valid saved game.\n";
                }
            }
            else if (stringEquals(command, "quit") || stringEquals(command, "exit")) {
                cout << "Leaving the game. Use 'save' before quitting to resume later.\n";
                running = false;
            }
            else {
                cout << "Unknown command. Type 'help' for the list.\n";
            }
        }

        if (isAction) {
            recordHistory(historyText, historyStats, historyCount, line, accepted,
                          energy, time, score);
            if (accepted && checkEndConditions(energy, time, objectives)) {
                gameOver = true;
                running = false;
            }
        }
    }

    if (gameOver) {
        bool victory = objectives[OBJ_TRAIN_PREPARED];
        if (victory) {
            objectives[OBJ_MISSION_WON] = true;
            printHeader("MISSION COMPLETE - THE LAST TRAIN DEPARTS");
            // Full Mission Victory: the bonus needs both rescues as well
            if (objectives[OBJ_PASSENGER_RESCUED] && objectives[OBJ_CAT_SECURED]) {
                applyScoreDelta(score, SCORE_MISSION_VICTORY);
                cout << "Full Mission Victory! (+" << SCORE_MISSION_VICTORY << " points)\n";
            }
        }
        else {
            objectives[OBJ_MISSION_FAILED] = true;
            printHeader("MISSION FAILED - YOU RAN OUT OF ENERGY OR TIME");
        }
        cout << "Final score: " << score << " / 520\n";
        renderObjectivesChecklist(objectives);

        writeGameSummaryReport(SUMMARY_FILE, score, energy, time, objectives, victory);
        if (appendSessionAudit(SUMMARY_FILE, historyText, historyStats, historyCount)) {
            cout << "Summary written to " << SUMMARY_FILE << "\n";
        }
        else {
            cout << "Could not write " << SUMMARY_FILE << ". Does the out folder exist?\n";
        }
    }

    freeHistory(historyText, historyStats, historyCount);
}