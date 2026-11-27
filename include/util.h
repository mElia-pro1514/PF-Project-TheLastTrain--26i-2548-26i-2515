#ifndef UTIL_H
#define UTIL_H

// Helper utilities for clamping, string comparisons, and screen control
int clampInt(int val, int minVal, int maxVal);
void trimWhitespace(char* str);
bool stringEquals(const char* a, const char* b);
void printHeader(const char* title);
void clearScreen();

//for our desgine 
void moveCursor(int row, int col);
void printAt(int row, int col, const char* text);
void printpaddedAt(int row, int col, const char* text, int width);
void flushScreen();
bool splitkeyvalue(const char* line,char key[],int keySize,char value[],int valueSize);
bool parseIntValue(const char* text, int& outvalue);

#endif // UTIL_H
