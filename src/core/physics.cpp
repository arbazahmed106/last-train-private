#include "physics.h"
#include "switches.h"
#include "util.h"

// Movement validation and resource adjustments without structures

// ---------------------------------------------------------------------------
// Vertical connections (stairs and lifts).
// building.txt draws these at the edges of the map and loadBuildingMap() has
// no output for them, so they are stored here as fixed tables.
// Every link is listed in BOTH directions, so one comparison per row is enough.
// Each row of VERTICAL_LINKS = { fromFloor, fromRoom, toFloor, toRoom } (1-based)
// VERTICAL_TYPES[i] holds the connection type of row i (parallel array).
// ---------------------------------------------------------------------------

const int NUM_VERTICAL_LINKS = 20;

const int VERTICAL_LINKS[NUM_VERTICAL_LINKS][4] = {
    // Staircases
    {1, 1, 2, 1}, {2, 1, 1, 1},   // S1: F1-R1 <-> F2-R1
    {2, 1, 3, 1}, {3, 1, 2, 1},   // S2: F2-R1 <-> F3-R1
    {4, 1, 5, 1}, {5, 1, 4, 1},   // S3: F4-R1 <-> F5-R1
    // Lift 1: the shaft sits between R2 and R3, so both rooms reach both rooms
    {1, 2, 2, 2}, {2, 2, 1, 2},   // F1-R2 <-> F2-R2
    {1, 2, 2, 3}, {2, 3, 1, 2},   // F1-R2 <-> F2-R3
    {1, 3, 2, 2}, {2, 2, 1, 3},   // F1-R3 <-> F2-R2
    {1, 3, 2, 3}, {2, 3, 1, 3},   // F1-R3 <-> F2-R3
    // Lift 2: any two of its stops F2-R4, F4-R4, F5-R4 (Floor 3 is bypassed)
    {2, 4, 4, 4}, {4, 4, 2, 4},   // F2-R4 <-> F4-R4
    {2, 4, 5, 4}, {5, 4, 2, 4},   // F2-R4 <-> F5-R4
    {4, 4, 5, 4}, {5, 4, 4, 4}    // F4-R4 <-> F5-R4
};

const char VERTICAL_TYPES[NUM_VERTICAL_LINKS] = {
    CONN_STAIRS, CONN_STAIRS, CONN_STAIRS, CONN_STAIRS, CONN_STAIRS, CONN_STAIRS,
    CONN_LIFT1,  CONN_LIFT1,  CONN_LIFT1,  CONN_LIFT1,
    CONN_LIFT1,  CONN_LIFT1,  CONN_LIFT1,  CONN_LIFT1,
    CONN_LIFT2,  CONN_LIFT2,  CONN_LIFT2,  CONN_LIFT2,  CONN_LIFT2,  CONN_LIFT2
};

// Returns true if floor and room are inside the building (1-5 and 1-4)
bool isValidRoom(int floor, int room) {
    return (floor >= 1 && floor <= NUM_FLOORS && room >= 1 && room <= ROOMS_PER_FLOOR);
}

// Reports whether there is a single-step link between two rooms and what kind it is.
// It does NOT decide whether the player may use it (that is canTraverse's job).
bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType) {
    outConnType = CONN_NONE;

    // Case 1: outside the building, or the same room
    if (!isValidRoom(fromF, fromR) || !isValidRoom(toF, toR)) {
        return false;
    }
    if (fromF == toF && fromR == toR) {
        return false;
    }

    // Case 2 and 3: same floor
    if (fromF == toF) {
        int difference = fromR - toR;
        if (difference != 1 && difference != -1) {
            return false;                       // not neighbours, e.g. R1 and R3
        }
        int smallerRoom = (fromR < toR) ? fromR : toR;
        outConnType = horizontalConn[fromF - 1][smallerRoom - 1];

        if (outConnType == CONN_DOOR || outConnType == CONN_WINDOW ||
            outConnType == CONN_LOCKED_DOOR) {
            return true;
        }
        if (outConnType != CONN_SOLID_WALL) {
            outConnType = CONN_NONE;            // anything else counts as no passage
        }
        return false;
    }

    // Case 4: different floors -> search the vertical table
    for (int i = 0; i < NUM_VERTICAL_LINKS; i++) {
        if (VERTICAL_LINKS[i][0] == fromF && VERTICAL_LINKS[i][1] == fromR &&
            VERTICAL_LINKS[i][2] == toF   && VERTICAL_LINKS[i][3] == toR) {
            outConnType = VERTICAL_TYPES[i];
            return true;
        }
    }
    return false;
}

// Decides whether the player is allowed through a connection that exists.
// Lift floor rules are checked again in handleMoveCommand with canUseLift1/2.
bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational) {
    if (!isValidRoom(targetFloor, targetRoom)) {
        return false;
    }

    if (connType == CONN_DOOR || connType == CONN_WINDOW || connType == CONN_STAIRS) {
        return true;
    }
    if (connType == CONN_LOCKED_DOOR) {
        return unlockFloor3Door(inventory, inventoryCount);
    }
    if (connType == CONN_LIFT1) {
        return true;                            // Lift 1 runs unconditionally
    }
    if (connType == CONN_LIFT2) {
        return (lift2Operational || emergencyTripsLeft > 0);
    }
    return false;                               // wall or no connection
}

// Gives the Energy and Time cost of travelling through one connection type
void getMoveCost(char connType, int& deltaEnergy, int& deltaTime) {
    if (connType == CONN_WINDOW) {
        deltaEnergy = COST_MOVE_WINDOW_ENERGY;
        deltaTime   = COST_MOVE_WINDOW_TIME;
    }
    else if (connType == CONN_LIFT1 || connType == CONN_LIFT2) {
        deltaEnergy = COST_MOVE_LIFT_ENERGY;
        deltaTime   = COST_MOVE_LIFT_TIME;
    }
    else {                                      // door, locked door, stairs
        deltaEnergy = COST_MOVE_ORDINARY_ENERGY;
        deltaTime   = COST_MOVE_ORDINARY_TIME;
    }
}

// Adds the changes and keeps Energy in 0..MAX_ENERGY and Time in 0..MAX_TIME
void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime) {
    energy = clampInt(energy + deltaEnergy, 0, MAX_ENERGY);
    time   = clampInt(time + deltaTime, 0, MAX_TIME);
}

// Adds points; the score can never drop below 0
void applyScoreDelta(int& score, int deltaScore) {
    score = score + deltaScore;
    if (score < 0) {
        score = 0;
    }
}

// Searches only the filled slots 0 .. inventoryCount-1
bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol) {
    for (int i = 0; i < inventoryCount && i < MAX_INVENTORY_CAPACITY; i++) {
        if (inventory[i] == itemSymbol) {
            return true;
        }
    }
    return false;
}

// Puts the item in the first free slot; fails when the inventory is full
bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    if (inventoryCount < 0 || inventoryCount >= MAX_INVENTORY_CAPACITY) {
        return false;
    }
    inventory[inventoryCount] = itemSymbol;
    inventoryCount++;
    return true;
}

// Removes the item and shifts the later items one slot left to close the gap
bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    int position = -1;
    for (int i = 0; i < inventoryCount && i < MAX_INVENTORY_CAPACITY; i++) {
        if (inventory[i] == itemSymbol) {
            position = i;
            break;
        }
    }
    if (position == -1) {
        return false;
    }

    for (int i = position; i < inventoryCount - 1; i++) {
        inventory[i] = inventory[i + 1];
    }
    inventoryCount--;
    inventory[inventoryCount] = ENT_NONE;       // tidy the freed slot
    return true;
}