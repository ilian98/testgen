#include<iostream>
#include<string.h>
#include<fstream>
#include<sstream>
#include<string>
#include<vector>
#include<cstdio>
#include<cstdlib>
#include "run_solution.h"
#include "tests_properties.h"
using namespace std;
void output_message (double points, string message) {
    cout << points << endl ;
    cerr << message << endl ;
    exit(0);
}
void check_arguments (int& argc, char**& argv, ifstream& inp, ifstream& out, ifstream& ans, vector <string>& solutions, string command="") {
    // a copy, so the missing file names can be added
    static vector <string> args;
    static vector <char*> ptrs;
    args.assign(argv,argv+argc);
    if (args.size()<2) output_message(0,"The program needs arguments!");
    // a test number instead of the input file, looked up in tests_properties.txt
    if ((args.size()>2)&&(tg_is_number(args[2])==true)) {
        tests_properties props;
        if (props.read("tests_properties.txt",true)==false) output_message(0,"Could not open tests_properties.txt to find test "+args[2]+"!");
        string name=props.name(stoi(args[2]));
        if (name.empty()==true) output_message(0,"Test "+to_string(stoi(args[2]))+" is not in tests_properties.txt!");
        args[2]=name;
    }
    int state=atoi(args[1].c_str());
    if (state<0) output_message(0,"The first argument must be 0 (check) or the number of a solution (1.."+to_string(solutions.size())+")!");
    if (state==0) {
        if (args.size()<4) output_message(0,"For the first option the checker needs input file, output file and correct output file (optional)!");
        if (args.size()==4) args.push_back(change_extension(args[2],"sol"));
    }
    else {
        if (state>(int)solutions.size()) {
            output_message(0,"There is no solution number "+to_string(state)+", the checker knows "+to_string(solutions.size())+"!");
        }
        if (args.size()<3) output_message(0,"For this option the checker needs input file and correct output file (optional)!");
        if (args.size()==3) {
            args.push_back(change_extension(args[2],"sol"));
            args.push_back(args[3]);
        }
        else if (args.size()==4) args.push_back(change_extension(args[2],"sol"));
    }
    // a test kept as its command is generated into in.txt, which becomes the input
    string error,input=tg_full_test(args[2],error);
    if (input.empty()==true) output_message(0,"Could not generate the test: "+error+"!");
    args[2]=input;
    ptrs.clear();
    for (auto& a : args) {
        ptrs.push_back(&a[0]);
    }
    ptrs.push_back(NULL);
    argc=(int)args.size(); argv=ptrs.data();

    inp.open(args[2]);
    if (inp.is_open()==false) output_message(0,"Could not open input file!");

    if (state>0) {
        string solution=solutions[state-1];
        bool generating=(args[3]==args[4]);
        run_result res=run_solution(solution,args[2],args[3],command);
        if (res.started==false) {
            if (generating==true) remove(args[3].c_str());
            output_message(0,"Could not run "+solution+": "+res.status+"!");
        }
        cout << solution << " working time: " << run_time_text(res) << endl ;
        if (res.ok==false) {
            string message=solution+" failed ("+res.status+")";
            if (generating==true) {
                remove(args[3].c_str());
                message+=", so "+args[3]+" was deleted";
            }
            output_message(0,message+"!");
        }
    }

    out.open(args[3]);
    if (!out) output_message(0,"Could not open output file!");
    ans.open(args[4]);
    if (!ans) output_message(0,"Could not open answer file!");
}
