#include "util.h"
#include <cctype>
#include <cstring>
#include<iostream>
#include <cstdlib>
using namespace std;
// Primitive helper utilities, clamping, and screen control
int clampInt(int val, int minVal, int maxVal)
{
    if (val < minVal)
    {
        return minVal;
    }

    if (val > maxVal)
    {
        return maxVal; 
    }
    return val;
}
void trimWhitespace(char* str)
{
    if (str == nullptr)
    return;
    int start = 0;
    while (isspace(str[start]))
    {
        start++;
    }
    int end = strlen(str) - 1;
    while (end >= start && isspace(str[end]))
    {
        end--;
    }
    int j = 0;
    for (int i = start; i <= end; i++)
    {
        str[j] = str[i];
        j++;
    }
    str[j] = '\0';
}
bool stringEquals(const char* a, const char* b)
{
    int i = 0;
    while (a[i] == b[i] && a[i] != '\0')
    {
        i++;
    }

    return a[i] == b[i];
}
    void printHeader(const char* title)
{
    cout << "------------------------" << endl;
    cout << title <<endl;
    cout << "------------------------" << endl;
}
    void clearScreen()
{
    system("cls");
}

