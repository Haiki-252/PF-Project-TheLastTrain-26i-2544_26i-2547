#ifndef UTIL_H
#define UTIL_H

// Helper utilities for clamping, string comparisons, and screen control
int clampInt(int val, int minVal, int maxVal);
void trimWhitespace(char* str);
bool stringEquals(const char* a, const char* b);
void printHeader(const char* title);
void clearScreen();

// Added: turns text like "F3-R2" into 0-based floor and room (floor 2, room 1)
bool parseRoomId(const char* text, int& floor, int& room);

#endif // UTIL_H
