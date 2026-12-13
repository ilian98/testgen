#include "testlib.h"
#include<iostream>
#include<vector>
#ifdef _WIN32
#include<windows.h>
#else
#include<unistd.h>
#endif
#define MAXN 1'000'000
#define MAX 1'000'000
using namespace std;
// the colors of the Windows console
#define DEFAULT_COLOR 7
#define GREEN 10
#define RED 12
void set_color (int color) {
    cout << flush;
#ifdef _WIN32
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE),color);
#else
    if (isatty(1)) cout << (color==GREEN?"\033[1;32m":(color==RED?"\033[1;31m":"\033[0m")) << flush;
#endif
}
int main (int argc, char* argv[]) {
    using namespace testgen_testlib;
    ensuref(argc>1,"The test validator needs arguments!");
    FILE* fin;
    fin=fopen(argv[1],"r");
    ensuref(fin!=NULL,"Wrong test name!");
    fclose(fin);
    freopen(argv[1],"r",stdin);
    registerValidation(argc,argv);

    int n=inf.readInt(1,MAXN,"N"); inf.readEoln();
    for (int i=0; i<n; i++) {
        if (i!=0) inf.readSpace();
        inf.readInt(0,MAX,"a_"+to_string(i));
    }
    inf.readEoln();
    inf.readEof();

    cout << n << endl ;
    set_color(GREEN);
    if (n<=MAXN) cout << "First subtask!\n";
    else {
        set_color(RED);
        cout << "? subtask!\n";
    }
    set_color(DEFAULT_COLOR);
    return 0;
}
