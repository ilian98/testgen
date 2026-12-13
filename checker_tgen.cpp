/* the core program has three arguments:
   - first - state of checking with the following values:
              = 0 - checks the solution file according the answer file
              = x>0 - generates solution file with name from the third argument using the x-th solution
   - second - name of the input file or its number in tests_properties.txt
   - third - name of the file to be checked or generated
   - fourth - name of the correct output file (optional - only for option 0) */
#include<iostream>
#include<vector>
#include "checker_tgen.h"
#define USE_CHECKER false
using namespace std;
int main (int argc, char** argv) {
    ifstream inp,out,ans;
    vector <string> solutions={
        "task_100p"
    };
    check_arguments(argc,argv,inp,out,ans,solutions,"");

#ifdef _WIN32
    string command="..\\checker\\checker "+string(argv[2])+" "+string(argv[4])+" "+string(argv[3]);
#else
    string command="../checker/checker "+string(argv[2])+" "+string(argv[4])+" "+string(argv[3]);
#endif
    if (USE_CHECKER==true) system(command.c_str());

    long long int out_val,ans_val;
    if (!(out >> out_val)) {
        cout << "Missing output in out!\n";
        return 0;
    }
    if (!(ans >> ans_val)) {
        cout << "Missing output in ans!\n";
        return 0;
    }
    if (out_val!=ans_val) {
        cout << "Different values: " << out_val << " " << ans_val << endl ;
        return 0;
    }
    char tmp;
    if (out >> tmp) {
        cout << "Extra output in out!\n";
        return 0;
    }

    cout << "OK!";
    cout << endl ;
    return 0;
}
