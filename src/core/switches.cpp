#include "switches.h"
#include "util.h"
#include "physics.h"
#include <iostream>
using namespace std;

// Door lock mechanics, lifts, and cabinet verification without structures
bool canUseLift1(int fromFloor, int toFloor) {
    if (fromFloor != toFloor && ((fromFloor == 1 || fromFloor == 2) && (toFloor == 1 || toFloor == 2))) {
        return 1;
    }
    else {
        return 0;
    }
}
bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft) {
    bool floors_valid;
    if (fromFloor != toFloor && ((fromFloor == 2 || fromFloor == 4 || fromFloor == 5) && (toFloor == 2 || toFloor == 4 || toFloor == 5))) {
        floors_valid = 1;
    }
    else {
        floors_valid = 0;
    }
    bool operational_Or_TripsLeft;
    if (lift2Operational || emergencyTripsLeft) {
        operational_Or_TripsLeft = 1;
    }
    else {
        operational_Or_TripsLeft = 0;
    }
    if (floors_valid && operational_Or_TripsLeft) {
        return 1;
    }
    else {
        return 0;
    }
}
bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount) {
    return (hasItem(inventory, inventoryCount, '<'));
}
bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES], int& score) {
    if (hasItem(inventory, inventoryCount, '*')) {
        removeItem(inventory, inventoryCount, '*');
        objectives[OBJ_FUSE_INSTALLED] = 1;
        if (objectives[OBJ_LIFT_PASS] == 1) {
            objectives[OBJ_LIFT2_ACTIVE] = 1;
        }
        applyScoreDelta(score, 20);
        return 1;
    }
    else {
        return 0;
    }
}
bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES]) {
    if (enteredCode != nullptr) {
        if (objectives[1] == 1 && objectives[2] == 1 && objectives[3] == 1) {
            if (stringEquals(enteredCode, "427")) {
                return 1;
            }
        }
    }
    else {
        return 0;
    }
    return 0;
}