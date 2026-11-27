#include <iostream>
#include "util.h"

using namespace std;

int main()
{
    cout << clampInt(120, 0, 100) << endl;
    cout << clampInt(-5, 0, 100) << endl;
    cout << clampInt(50, 0, 100) << endl;

    return 0;
}