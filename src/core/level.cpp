#include "level.h"
#include "util.h"
#include <sstream>
#include <fstream>
#include <string>
#include <iostream>
using namespace std;

// Modular implementation using primitive arrays for map parsing and verification
const char* getEntityName(char entitySymbol){

    if (entitySymbol == ENT_MASTER_KEY) {
        return "Master Key";}
    else if (entitySymbol == ENT_CLUE_4) {
        return "Clue 4";}
    else if (entitySymbol == ENT_CLUE_2) {
        return "Clue 2";}
    else if (entitySymbol == ENT_CLUE_7) {
        return "Clue 7";}
    else if (entitySymbol == ENT_EMERGENCY_TOOLKIT) {
        return "Emergency Toolkit";}
    else if (entitySymbol == ENT_ENERGY_PACK) {
        return "Energy Pack";}
    else if (entitySymbol == ENT_CABINET_TRAIN_KEY) {
        return "Cabinet / Train Key";}
    else if (entitySymbol == ENT_PASSENGER) {
        return "Passenger";}
    else if (entitySymbol == ENT_CAT) {
        return "Cat";}
    else if (entitySymbol == ENT_FUSE) {
        return "Fuse";}
    else if (entitySymbol == ENT_LIFT_PASS) {
        return "Lift Pass";}
    else if (entitySymbol == ENT_CONTROL_PANEL) {
        return "Control Panel";}
    else if (entitySymbol == ENT_MEDICAL_KIT) {
        return "Medical Kit";}
    else if (entitySymbol == ENT_EMERGENCY_CARD) {
        return "Emergency Access Card";}
    else if (entitySymbol == ENT_OBSERVATION_TOKEN) {
        return "Observation Token";}
    else if (entitySymbol == ENT_CAT_CARRIER) {
        return "Cat Carrier";}
    else {
        return "Unknown entity";}
}

bool validateStartingRoom(int startFloor, int startRoom,
                          const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {

    // startFloor and startRoom are room numbers (1-based), e.g. F3-R2 = 3, 2.
    // Convert them to array indexes (0-based) before using the array.
    int floorIndex = startFloor - 1;
    int roomIndex = startRoom - 1;

    if (floorIndex < 0 || floorIndex >= NUM_FLOORS)
     return false;
    if (roomIndex < 0 || roomIndex >= ROOMS_PER_FLOOR)
     return false;

    if (roomIndex > 0) {
        if (horizontalConn[floorIndex][roomIndex - 1] == 'D' ||
            horizontalConn[floorIndex][roomIndex - 1] == 'W' ||
            horizontalConn[floorIndex][roomIndex - 1] == 'L') {
            return true;
        }
    }

    if (roomIndex < ROOMS_PER_FLOOR - 1) {
        if (horizontalConn[floorIndex][roomIndex] == 'D' ||
            horizontalConn[floorIndex][roomIndex] == 'W' ||
            horizontalConn[floorIndex][roomIndex] == 'L') {
            return true;
        }
    }
    return false;
}

bool loadBuildingMap(const char* filename,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {

    ifstream file(filename);

    if (!file) {
        return false;
    }

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entityCounts[f][r] = 0;

            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) {
                roomEntities[f][r][e] = ENT_NONE;
            }
        }

        for (int c = 0; c < ROOMS_PER_FLOOR - 1; c++) {
            horizontalConn[f][c] = CONN_NONE;
        }
    }

    string line;
    int lineNumber = 0;

    while (getline(file, line)) {

        if (lineNumber >= 2 && lineNumber <= 14 &&
            (lineNumber - 2) % 3 == 0) {

            int floor = NUM_FLOORS - 1 - ((lineNumber - 2) / 3);

            for (int r = 0; r < ROOMS_PER_FLOOR - 1; r++) {

                horizontalConn[floor][r] = CONN_NONE;

                string leftLabel = "F" + to_string(floor + 1)
                                   + "-R" + to_string(r + 1);

                string rightLabel = "F" + to_string(floor + 1)
                                    + "-R" + to_string(r + 2);

                size_t leftPos = line.find(leftLabel);
                size_t rightPos = line.find(rightLabel);

                if (leftPos == string::npos ||
                    rightPos == string::npos ||
                    leftPos + leftLabel.length() > rightPos) {
                    return false;
                }

                for (size_t i = leftPos + leftLabel.length();
                     i < rightPos; i++) {

                    char ch = line[i];

                    if (ch == CONN_LOCKED_DOOR &&
                        i + 1 < line.length() &&
                        line[i + 1] >= '0' && line[i + 1] <= '9') {

                        i++; // Skip lift number
                        continue;
                    }

                    if (ch == CONN_DOOR ||
                        ch == CONN_WINDOW ||
                        ch == CONN_SOLID_WALL ||
                        ch == CONN_LOCKED_DOOR) {

                        horizontalConn[floor][r] = ch;
                        break;
                    }
                }
            }
        }

        if (lineNumber >= 3 && lineNumber <= 15 &&
            (lineNumber - 3) % 3 == 0) {

            int floor = NUM_FLOORS - 1 - ((lineNumber - 3) / 3);

            int barsSeen = 0;

            for (size_t i = 0; i < line.length(); i++) {

                char ch = line[i];

                if (ch == '|') {
                    barsSeen++;
                    continue;
                }

               int room = -1;

if (floor == 3) {
    room = barsSeen - 1;
}
else {
    room = barsSeen - 2;
}
                if (room < 0 || room >= ROOMS_PER_FLOOR) {
                    continue;
                }

                bool isEntity =
                    ch == ENT_MASTER_KEY ||
                    ch == ENT_ENERGY_PACK ||
                    ch == ENT_EMERGENCY_TOOLKIT ||
                    ch == ENT_CLUE_4 ||
                    ch == ENT_FUSE ||
                    ch == ENT_CAT ||
                    ch == ENT_CONTROL_PANEL ||
                    ch == ENT_LIFT_PASS ||
                    ch == ENT_PASSENGER ||
                    ch == ENT_MEDICAL_KIT ||
                    ch == ENT_EMERGENCY_CARD ||
                    ch == ENT_CLUE_2 ||
                    ch == ENT_CLUE_7 ||
                    ch == ENT_CABINET_TRAIN_KEY ||
                    ch == ENT_CAT_CARRIER ||
                    ch == ENT_OBSERVATION_TOKEN;

                if (isEntity &&
                    entityCounts[floor][room] < MAX_ENTITIES_PER_ROOM) {

                    int index = entityCounts[floor][room];

                    roomEntities[floor][room][index] = ch;

                    entityCounts[floor][room]++;
                }
            }
        }

        lineNumber++;
    }
    return true;
}

    bool loadInitialState(const char* filename,
                      int& playerFloor, int& playerRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY],
                      int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES],
                      int& emergencyTripsLeft){

                        ifstream file(filename);

                        if (!file) {
                        return false;
                                    }
                            playerFloor = -1;
                            playerRoom = -1;

                            energy = 0;
                            time = 0;
                            score = 0;

                            inventoryCount = 0;
                            emergencyTripsLeft = 0;

                            for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) {
                                inventory[i] = ENT_NONE;
                            }

                            for (int i = 0; i < NUM_OBJECTIVES; i++) {
                                objectives[i] = false;
                                }
                            string line;

                            while (getline(file, line)) {
                                if (line.find("INITIAL_TIME") != string::npos) {
                                    size_t position = line.find(':');
                                    string value = line.substr(position + 1);

                                    stringstream ss(value);
                                    ss >> time;
                                }

                                if (line.find("INITIAL_SCORE") != string::npos) {
                                    size_t position = line.find(':');
                                    string value = line.substr(position + 1);

                                    stringstream ss(value);
                                    ss >> score;
                                }
                                if (line.find("INITIAL_ENERGY") != string::npos) {
                                    size_t position = line.find(':');

                                    string value = line.substr(position + 1);
                                    stringstream ss(value);
                                    ss >> energy;

                                                                    }
                                if (line.find("PASSENGER_RESCUED") != string::npos) {
                                    objectives[OBJ_PASSENGER_RESCUED] =
                                        (line.find("YES") != string::npos);
                                }

                                if (line.find("CAT_RESCUED") != string::npos) {
                                    objectives[OBJ_CAT_SECURED] =
                                        (line.find("YES") != string::npos);
                                                                }
                                if (line.find("CABINET_UNLOCKED") != string::npos) {
                                size_t position = line.find(':');
                                string value = line.substr(position + 1);

                                if (value.find("YES") != string::npos) {
                                    objectives[OBJ_CABINET_UNLOCKED] = true;
                                }
                                }       

                                if (line.find("TRAIN_KEY_COLLECTED") != string::npos) {
                                size_t position = line.find(':');
                                string value = line.substr(position + 1);

                                if (value.find("YES") != string::npos) {
                                    objectives[OBJ_TRAIN_KEY] = true;
                                }
                                }

                                if (line.find("FUSE_INSTALLED") != string::npos) {
                                size_t position = line.find(':');
                                string value = line.substr(position + 1);

                                if (value.find("YES") != string::npos) {
                                    objectives[OBJ_FUSE_INSTALLED] = true;
                                }
                                }

                                if (line.find("LIFT_PASS_COLLECTED") != string::npos) {
                                size_t position = line.find(':');
                                string value = line.substr(position + 1);

                                if (value.find("YES") != string::npos) {
                                    objectives[OBJ_LIFT_PASS] = true;
                                }
                                }

                                if (line.find("TRAIN_PREPARED") != string::npos) {
                                size_t position = line.find(':');
                                string value = line.substr(position + 1);

                                if (value.find("YES") != string::npos) {
                                    objectives[OBJ_TRAIN_PREPARED] = true;
                                }
                                }

                                if (line.find("CLUES_COLLECTED") != string::npos) {
                                size_t position = line.find(':');
                                string value = line.substr(position + 1);

                                if (value.find("4") != string::npos) {
                                    objectives[OBJ_CLUE_4] = true;
                                }

                                if (value.find("2") != string::npos) {
                                    objectives[OBJ_CLUE_2] = true;
                                }

                                if (value.find("7") != string::npos) {
                                    objectives[OBJ_CLUE_7] = true;
                                }
                                }

                            }

    return true;
}
