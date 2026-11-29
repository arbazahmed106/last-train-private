#include "logger.h"
#include "util.h"
#include <fstream>
#include <iostream>
using namespace std;
// File persistence for savegame.txt and game_summary.txt using primitive variables

bool saveGameStateToFile(const char* filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){

                            ofstream file(filename);
                            if (!file) {
                                return false;
                            }
                            file << playerFloor << endl;
                            file << playerRoom << endl;
                            file << energy << endl;
                            file << time << endl;
                            file << score << endl;

                            file << inventoryCount << endl;
                            for (int i = 0; i < inventoryCount; i++) {
                                file << inventory[i] << endl;
                         }
                            file << emergencyTripsLeft << endl;

                            for (int i = 0; i < NUM_OBJECTIVES; i++) {
                                file << objectives[i] << endl;
                            }
                            for (int floor = 0; floor < NUM_FLOORS; floor++) {

                                 for (int room = 0; room < ROOMS_PER_FLOOR; room++) {

                                    file << entityCounts[floor][room] << endl;

                                      for (int entity = 0; entity < entityCounts[floor][room]; entity++) {

                                             file << roomEntities[floor][room][entity] << endl;
                                          }}}

                                          file.close();
                                          return true;
        
}

bool loadGameStateFromFile(const char* filename,
                           int& playerFloor, int& playerRoom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){

                            ifstream file(filename);
                            if (!file) {
                                return false;
                            }
                            file >> playerFloor;
                            file >> playerRoom;
                            file >> energy;
                            file >> time;
                            file >> score;

                            if (!file) {
                            return false;
                            }

                            file >> inventoryCount;

                            if (inventoryCount < 0 || inventoryCount > MAX_INVENTORY_CAPACITY) {
                            return false;}

                            for (int i = 0; i < inventoryCount; i++) {
                                file >> inventory[i];
                            }

                            file >> emergencyTripsLeft;

                            for (int i = 0; i < NUM_OBJECTIVES; i++) {
                                int objectiveValue;
                                 file >> objectiveValue;

                                    if (!file || (objectiveValue != 0 && objectiveValue != 1)) {
                                        return false;
                                    }

                                    objectives[i] = (objectiveValue == 1);
                                
                            }
                        

                            for (int floor = 0; floor < NUM_FLOORS; floor++) {
                                for (int room = 0; room < ROOMS_PER_FLOOR; room++) {
                                    file >> entityCounts[floor][room];

                                    if (entityCounts[floor][room] < 0 ||
                                    entityCounts[floor][room] > MAX_ENTITIES_PER_ROOM) {
                                    return false;
                                    }

                                    for (int entity = 0; entity < entityCounts[floor][room]; entity++) {
                                        file >> roomEntities[floor][room][entity];
                                    }
                                }
                            }
                            if(!file) {
                                return false;
                            }

                            file.close();
                            return true;
                           }

                 void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory){

                                ofstream file(filename);
                                if (!file) {
                                    return;}

                                    file << "THE LAST TRAIN - GAME SUMMARY" << endl;
                                    file << "Final Score: " << score << endl;
                                    file << "Remaining Energy: " << remainingEnergy << endl;
                                    file << "Remaining Time: " << remainingTime << endl;

                                    file << "Objectives Status:" << endl;
                                    for (int i = 0; i < NUM_OBJECTIVES; i++) {
                                        file << "Objective " << i + 1 << ": ";
                                        if (objectives[i]) {
                                            file << "Completed" << endl;
                                        } else {
                                            file << "Not Completed" << endl;    
                                                                }      }  
                                                                
                                    file << "\nGame Result: ";

                                    if (victory) {
                                        file << "VICTORY" << endl;
                                    }
                                    else {
                                        file << "DEFEAT" << endl;
                                    }

                                    file.close();
                            }
