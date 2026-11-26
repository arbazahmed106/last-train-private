#include "level.h"
#include "util.h"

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
                          const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]){

    if (startFloor < 0 || startFloor >= NUM_FLOORS) {
        return false;}
    if (startRoom < 0 || startRoom >= ROOMS_PER_FLOOR) {
        return false;}

    if (startRoom > 0) {
    if (horizontalConn[startFloor][startRoom - 1] != '#') {
        return true;
    }
}    

    if (startRoom < ROOMS_PER_FLOOR - 1) {
    if (horizontalConn[startFloor][startRoom] != '#') {
        return true;    
                  }
                }
    return false;
            }