#include "util.h"
#include <cctype>
#include <cstring>
#include<iostream>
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

void trimWhitespace(char* str){
    if (str == nullptr){
    return;
    }
    int start = 0;
    while (isspace((unsigned char)str[start])){
        start++;
    }
    int end = strlen(str) - 1;
    while (end >= start && isspace((unsigned char)str[end]))
    {
        end--;
    }
    int j = 0;
    for (int i = start; i <= end; i++){
        str[j] = str[i];
        j++;
    }
    str[j] = '\0';
}

bool stringEquals(const char* a, const char* b){
    if(a==nullptr || b==nullptr){
        return false;
    }
    int i = 0;
    while (a[i] == b[i] && a[i] != '\0'){
        i++;
    }
    return a[i] == b[i];
}

void printHeader(const char* title){
    cout<<"====================================" << endl;
    cout<<(title==nullptr? "": title)<<endl;
    cout<<"====================================" << endl;
}

void clearScreen(){
    cout << "\033[2J\033[H";
}



//this code is added for our game desgine
void moveCursor(int row, int col){
    if(!(row<1||col<1)){
        cout<<"\033["<<row<<";"<<col<<"H";
    }
}

void printAt(int row, int col, const char* text){
    if(text!=nullptr){
        moveCursor(row,col);
        cout<<text;
    }else{
        return;
    }
}

void printpaddedAt(int row, int col, const char* text, int width){
    if(!(width<1)){
        moveCursor(row,col);
        int i=0;
        if(text!=nullptr){
            while(text[i]!='\0'&& i<width){
                cout<<text[i];
                i++;
            }
        }
        while(i<width){
            cout<<" ";
            i++;
        }
    }else{
        return;
    }
}

void flushScreen(){
    cout<<flush;
}

bool splitkeyvalue(const char* line,char key[],int keySize,char value[],int valueSize){
    if (key==nullptr||value==nullptr||keySize<1||valueSize<1){
       return false;
    }
    int colon=-1;
    for(int i=0;line[i]!='\0';i++){
        if(line[i]==':'){
            colon=i;
            break;
        }
    }
    if(colon<0||colon>=keySize){
        return false;
    }
    for(int i=0;i<colon;i++){
        key[i]=line[i];
    }
    key[colon]='\0';
    int val=0;
    for(int i=colon+1;line[i]!='\0'&&val<valueSize-1;i++){
        value[val]=line[i];
        val++;
    }
    value[val]='\0';
    trimWhitespace(key);
    trimWhitespace(value);
    return true;
}

bool parseIntValue(const char* text, int& outvalue){
    if(text==nullptr){
        return false;
    }
    int i=0;
    bool neg=false;
    if(text[0]=='-'){
        neg=true;
        i=1;
    }
    if(text[i]=='\0'){
        return false;
    }
    long number=0;
    for(;text[i]!='\0';i++){
        if(text[i]<'0' || text[i]>'9'){
        return false;
    }
      number=number*10+(text[i]-'0');
      if(number>1000000){
            return false;
        }
    }
    outvalue=(int)(neg? -number:number);
    return true;
}