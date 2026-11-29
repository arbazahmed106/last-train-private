#include "simulator.h"
#include "level.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include <iostream>
using namespace std;

// Sets every array to a known empty value before any file is read,
// so no slot is ever left holding garbage.
void clearGameArrays(char inventory[MAX_INVENTORY_CAPACITY],
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) {
        inventory[i] = ENT_NONE;
    }
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int g = 0; g < ROOMS_PER_FLOOR - 1; g++) {
            horizontalConn[f][g] = CONN_NONE;
        }
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entityCounts[f][r] = 0;
            for (int k = 0; k < MAX_ENTITIES_PER_ROOM; k++) {
                roomEntities[f][r][k] = ENT_NONE;
            }
        }
    }
}

// Reads one line from the keyboard (or a piped test file).
// Returns false when the input has ended.
bool readLine(char buffer[], int size) {
    if (!cin.getline(buffer, size)) {
        if (cin.eof()) {
            return false;
        }
        cin.clear();                     // line too long: drop the rest of it
        cin.ignore(10000, '\n');
        buffer[0] = '\0';
    }
    trimWhitespace(buffer);
    return true;
}

// Shows the start menu and returns 1 (new game), 2 (load game) or 3 (quit)
int showMainMenu() {
    char choice[MAX_LINE_LEN];
    while (true) {
        cout << "\n1. New game\n2. Load saved game\n3. Quit\nChoose 1-3: ";
        if (!readLine(choice, MAX_LINE_LEN)) {
            return 3;                    // no more input: quit
        }
        if (stringEquals(choice, "1")) return 1;
        if (stringEquals(choice, "2")) return 2;
        if (stringEquals(choice, "3")) return 3;
        cout << "Please type 1, 2 or 3.\n";
    }
}

// Asks for a starting room until it is valid and reachable.
// Returns false only if the input ends before a valid room is given.
bool promptStartRoom(int& playerFloor, int& playerRoom,
                     const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    char text[MAX_LINE_LEN];
    while (true) {
        cout << "Choose your starting room (F1-R1 to F5-R4): ";
        if (!readLine(text, MAX_LINE_LEN)) {
            return false;
        }
        int floor = 0;
        int room = 0;
        if (!parseRoomCode(text, floor, room)) {
            cout << "Invalid room code. Example: F1-R1\n";
            continue;
        }
        if (!validateStartingRoom(floor, room, horizontalConn)) {
            cout << "That room cannot be used as a starting room.\n";
            continue;
        }
        playerFloor = floor;
        playerRoom = room;
        return true;
    }
}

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
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR] = { { 0 } };

    const char* mapFile = "./data/building.txt";
    const char* initStateFile = "./data/initial-state.txt";
    const char* saveFile = "./out/savegame.txt";

    clearGameArrays(inventory, horizontalConn, roomEntities, entityCounts);

    if (!loadBuildingMap(mapFile, horizontalConn, roomEntities, entityCounts)) {
        cerr << "Error: Could not load " << mapFile << "\n";
        return 1;
    }

    if (!loadInitialState(initStateFile, playerFloor, playerRoom, energy, time, score,
                          inventory, inventoryCount, objectives, emergencyTripsLeft)) {
        cerr << "Error: Could not load " << initStateFile << "\n";
        return 1;
    }

    cout << "===========================================\n";
    cout << " THE LAST TRAIN - SIMULATION INITIALIZED   \n";
    cout << "===========================================\n";

    bool ready = false;
    while (!ready) {
        int choice = showMainMenu();

        if (choice == 1) {
            if (!promptStartRoom(playerFloor, playerRoom, horizontalConn)) {
                return 0;                // input ended
            }
            ready = true;
        }
        else if (choice == 2) {
            if (loadGameStateFromFile(saveFile, playerFloor, playerRoom, energy, time, score,
                                      inventory, inventoryCount, objectives,
                                      emergencyTripsLeft, roomEntities, entityCounts)) {
                cout << "Saved game loaded.\n";
                ready = true;
            }
            else {
                cout << "No valid saved game found in " << saveFile << ".\n";
            }
        }
        else {
            cout << "Goodbye.\n";
            return 0;
        }
    }

    runSimulation(playerFloor, playerRoom, energy, time, score,
                  inventory, inventoryCount, objectives, emergencyTripsLeft,
                  horizontalConn, roomEntities, entityCounts);

    return 0;
}