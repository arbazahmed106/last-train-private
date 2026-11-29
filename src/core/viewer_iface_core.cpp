#include "viewer_iface.h"
#include "util.h"
#include <iostream>
#include <string>
using namespace std;

// Terminal UI and dashboard rendering using primitive parameters
void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft){

    cout << "======= THE LAST TRAIN =======" << endl;
    cout << "Floor: " << playerFloor << endl;
    cout << "Room: " << playerRoom << endl;
    cout << "Energy: " << energy << endl;
    cout << "Time: " << time << endl;
    cout << "Score: " << score << endl;
    cout << "Inventory: ";

    for (int i = 0; i < inventoryCount; i++) {
    cout << inventory[i] << " ";
    }

    cout << endl;
    cout << "Emergency Trips Left: " << emergencyTripsLeft << endl;
                     }
    
void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount){

    cout << "===== ROOM DETAILS =====" << endl;
    cout << "Floor: " << floor << endl;
    cout << "Room: " << room << endl;

  if (entityCount == 0) {
    cout << "No entities in this room." << endl;
    }
  else {
    cout << "Entities in Room:" << endl;

    for (int i = 0; i < entityCount; i++) {
       if (roomEntities[floor - 1][room - 1][i] == ENT_MASTER_KEY) {
        cout << "Master Key" << endl;
        }
       else if (roomEntities[floor - 1][room - 1][i] == ENT_CLUE_4) {
        cout << "Clue 4" << endl;
        }
         else if (roomEntities[floor - 1][room - 1][i] == ENT_CLUE_2) {
        cout << "Clue 2" << endl;
        }
       else if (roomEntities[floor - 1][room - 1][i] == ENT_CLUE_7) {
        cout << "Clue 7" << endl;
        }
       else if (roomEntities[floor - 1][room - 1][i] == ENT_EMERGENCY_TOOLKIT) {
        cout << "Emergency Toolkit" << endl;
        }
       else if (roomEntities[floor - 1][room - 1][i] == ENT_ENERGY_PACK) {
        cout << "Energy Pack" << endl;
        }
       else if (roomEntities[floor - 1][room - 1][i] == ENT_OBSERVATION_TOKEN) {
        cout << "Observation Token" << endl;
        }
       else if (roomEntities[floor - 1][room - 1][i] == ENT_CABINET_TRAIN_KEY) {
        cout << "Cabinet / Train Key" << endl;
        }
       else if (roomEntities[floor - 1][room - 1][i] == ENT_PASSENGER) {
        cout << "Passenger" << endl;
        }
       else if (roomEntities[floor - 1][room - 1][i] == ENT_CAT) {
        cout << "Cat" << endl;
        }
       else if (roomEntities[floor - 1][room - 1][i] == ENT_FUSE) {
        cout << "Fuse" << endl;
        }
       else if (roomEntities[floor - 1][room - 1][i] == ENT_LIFT_PASS) {
        cout << "Lift Pass" << endl;
       }
        else if (roomEntities[floor - 1][room - 1][i] == ENT_CONTROL_PANEL) {
        cout << "Control Panel" << endl;   }
        else if (roomEntities[floor - 1][room - 1][i] == ENT_MEDICAL_KIT) {
        cout << "Medical Kit" << endl;   }
        else if (roomEntities[floor - 1][room - 1][i] == ENT_EMERGENCY_CARD) {
        cout << "Emergency Access Card" << endl;   }
        else if (roomEntities[floor - 1][room - 1][i] == ENT_CAT_CARRIER) {
        cout << "Cat Carrier" << endl;   }
        else {
        cout << "Unknown entity" << endl;}
        }
    }
}
                       
void renderAsciiBuilding(int playerFloor, int playerRoom) {

    cout << "\n========== BUILDING MAP ==========" << endl;

    for (int f = NUM_FLOORS - 1; f >= 0; f--) {

    cout << "Floor " << f + 1 << ": ";

    for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
        if (f + 1 == playerFloor && r + 1 == playerRoom) {
        cout << "[YOU] "; 
        } else {
        cout << "[R" << r + 1 << "] ";
        }
    }

    cout << endl;
}
}

void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES]){

    cout << "\n===== OBJECTIVES CHECKLIST =====" << endl;

    string objectiveNames[NUM_OBJECTIVES] = {
    "Master Key",
    "Clue 4",
    "Clue 2",
    "Clue 7",
    "Cabinet Unlocked",
    "Train Key",
    "Fuse Collected",
    "Fuse Installed",
    "Lift Pass",
    "Lift 2 Activated",
    "Passenger Rescued",
    "Cat Carrier",
    "Cat Secured",
    "Train Prepared",
    "Mission Won",
    "Mission Failed"
};
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
cout << objectiveNames[i] << ": " << (objectives[i] ? "Completed" : "Incomplete") << endl; 
}    
}
