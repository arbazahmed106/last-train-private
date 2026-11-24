

// Primitive helper utilities, clamping, and screen control
#include "util.h"
#include <iostream>
#include <cstdlib>
using namespace std;

// Primitive helper utilities, clamping, and screen control
int clampInt(int val, int minVal, int maxVal) {

if(val < minVal){
    return minVal;}
else if(val > maxVal){
    return maxVal;}
else{
    return val;}
}

void trimWhitespace(char* str) {

    int length = 0;
    while (str[length] != '\0') {
        length++;}

    int start = 0;
    while (str[start] == ' ') {
        start++;}

    int end = length - 1;
    while (end >= start && str[end] == ' ') {
        end--;}

    if (end < start) {
    str[0] = '\0';
    return;}

    for (int i = start; i <= end; i++) {
        str[i - start] = str[i];}

    str[end - start + 1] = '\0';
}

bool stringEquals(const char* a, const char* b){

    int i = 0;
    while (a[i] != '\0' && b[i] != '\0'){
        if(a[i] != b[i]){
        return false;}
        i++;
    }
    return a[i] == '\0' && b[i] == '\0';
}

void printHeader(const char* title){

    cout << "===========" << endl;
    cout << title << endl;
    cout << "===========" << endl;
}

void clearScreen(){

    system("clear");
}