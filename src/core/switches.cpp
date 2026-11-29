#include "switches.h"
#include "util.h"
#include "physics.h"

// Door lock mechanics, lifts, and cabinet verification without structures

// Returns true if 'floor' is one of the floors that Lift 1 serves (1 or 2)
bool isLift1Floor(int floor) {
    return (floor == 1 || floor == 2);
}

// Returns true if 'floor' is one of the floors that Lift 2 serves (2, 4 or 5)
bool isLift2Floor(int floor) {
    return (floor == 2 || floor == 4 || floor == 5);
}

// Lift 1 works unconditionally between Floors 1 and 2
bool canUseLift1(int fromFloor, int toFloor) {
    if (fromFloor == toFloor) {
        return false;
    }
    return (isLift1Floor(fromFloor) && isLift1Floor(toFloor));
}

// Lift 2 needs valid stops AND (repaired OR at least one emergency trip left)
bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft) {
    bool floorsValid = (fromFloor != toFloor) &&
                       isLift2Floor(fromFloor) && isLift2Floor(toFloor);

    bool hasPower = lift2Operational || (emergencyTripsLeft > 0);

    return (floorsValid && hasPower);
}

// The locked door F3-R1 <-> F3-R2 opens only with the Master Key
bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount) {
    return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
}

// Installs the Fuse at the Control Panel. The caller checks the player is in F3-R4.
bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                             bool objectives[NUM_OBJECTIVES], int& score) {
    if (!hasItem(inventory, inventoryCount, ENT_FUSE)) {
        return false;
    }

    removeItem(inventory, inventoryCount, ENT_FUSE);
    objectives[OBJ_FUSE_INSTALLED] = true;
    applyScoreDelta(score, SCORE_INSTALL_FUSE);

    // Normal Lift 2 operation needs both the Fuse and the Lift Pass
    if (objectives[OBJ_LIFT_PASS]) {
        objectives[OBJ_LIFT2_ACTIVE] = true;
    }
    return true;
}

// The cabinet opens only after all three clues are found AND the code is exactly "427"
bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES]) {
    if (enteredCode == nullptr) {
        return false;
    }
    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7]) {
        return false;
    }
    return stringEquals(enteredCode, "427");
}