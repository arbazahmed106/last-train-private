
#include <iostream>
#include "level.h"

using namespace std;

int main() {

    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1];
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR];

    int playerFloor, playerRoom;
    int energy, time, score;

    char inventory[MAX_INVENTORY_CAPACITY];
    int inventoryCount;

    bool objectives[NUM_OBJECTIVES];
    int emergencyTripsLeft;

    bool result = loadBuildingMap(
        "data/building.txt",
        horizontalConn,
        roomEntities,
        entityCounts
    );

    if (!result) {
        cout << "Failed to load map!" << endl;
        return 1;
    }

    cout << "Map loaded successfully!" << endl;

    for (int f = 0; f < NUM_FLOORS; f++) {
        cout << "\nFloor " << f + 1 << ": ";

        for (int r = 0; r < ROOMS_PER_FLOOR - 1; r++) {
            cout << horizontalConn[f][r] << " ";
        }
    }

    cout << "\n\n--- Entities ---\n";

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            cout << "F" << f + 1 << "-R" << r + 1 << ": ";

            for (int e = 0; e < entityCounts[f][r]; e++) {
                cout << roomEntities[f][r][e] << " ";
            }

            cout << endl;
        }
    }

    if (loadInitialState(
            "data/initial-state.txt",
            playerFloor, playerRoom,
            energy, time, score,
            inventory, inventoryCount,
            objectives, emergencyTripsLeft
        )) {

        cout << "\nInitial state loaded successfully!\n";

        cout << "Player Floor: " << playerFloor << endl;
        cout << "Player Room: " << playerRoom << endl;

        cout << "Energy: " << energy << endl;
        cout << "Time: " << time << endl;
        cout << "Score: " << score << endl;

        cout << "Inventory Count: " << inventoryCount << endl;
        cout << "Emergency Trips Left: " << emergencyTripsLeft << endl;

        cout << "\nObjectives:\n";

        for (int i = 0; i < NUM_OBJECTIVES; i++) {
            cout << "Objective " << i << ": "
                 << objectives[i] << endl;
        }
    }
    else {
        cout << "\nFailed to load initial state!\n";
    }

    return 0;
}
