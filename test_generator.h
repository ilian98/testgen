/* the bookkeeping of the test generator (see README.md)
   usage: test_generator [-y] [-auto-seeds[:N] [-next] | -manual-seeds] <test name> <parameters...> [orig:N] [try:T]
    -y             answers "yes" to the overwrite questions
    -auto-seeds:N  tries seeds until good_test() is true, at most N of them
    -next          with -auto-seeds: starts after the last tried seed (from last_seed.txt)
    -manual-seeds  asks for every seed whether to keep the test
   without arguments it reads a test's command from stdin and writes the test to in.txt
   #define WRITE_ONLY_COMMAND true before including this file to keep only the commands in the input files */
#ifndef TEST_GENERATOR_H
#define TEST_GENERATOR_H
#ifndef WRITE_ONLY_COMMAND
#define WRITE_ONLY_COMMAND false
#endif
#include<iostream>
#include<fstream>
#include<sstream>
#include<string>
#include<vector>
#include<map>
#include<algorithm>
#include<cstdio>
#include<cstdlib>
#include<cctype>
#ifdef _WIN32
#include<io.h>
#else
#include<unistd.h>
#endif
#include "run_solution.h"
#include "tests_properties.h"
using namespace std;
// generate_test.h is included before this file

// what check_tests decided, for another_seed and save_test
struct tg_plan_t {
    bool ready=false;
    string test_name;
    tests_properties props;                 // tests_properties.txt after the change
    vector <pair <string, string>> renames; // the moved tests of an insert
    int mode=0;                             // 0 - one seed, 1 - -auto-seeds, 2 - -manual-seeds
    int max_tries=1000;
    bool fixed_try=false;                   // try:T given without a seed option
    int fixed_value=0;                      // its T
    bool sampled=false;                     // another_seed was called
    int first_attempt=0;                    // the first tried seed
    int attempt=0;                          // the current seed (0 - without try:T)
    vector <string> seed_base;              // the command without the tried try:T
};
tg_plan_t tg_plan;
vector <string> tg_seed_words;
vector <char*> tg_seed_ptrs;

// the T of the last used seed (0 - without try:T), for -next
int tg_read_last_seed () {
    ifstream fin("last_seed.txt");
    int t=0;
    if ((!(fin >> t))||(t<0)) t=0;
    return t;
}
void tg_write_last_seed (int t) {
    ofstream fout("last_seed.txt",ios::trunc);
    fout << t << "\n";
}
// with WRITE_ONLY_COMMAND the generated test is in in.txt
string tg_test_file (const string& test_name) {
    if ((WRITE_ONLY_COMMAND==true)&&(test_name==tg_plan.test_name)) return "in.txt";
    return test_name;
}
void validate_test (const string& test_name) {
#ifdef _WIN32
    string command="test_validator \""+tg_test_file(test_name)+"\"";
#else
    string command="./test_validator \""+tg_test_file(test_name)+"\"";
#endif
    int code=system(command.c_str());
    (void)code;
}
// the command with the current seed, for register_test
void tg_set_seed (int& seed_argc, char**& seed_argv) {
    tg_seed_words=tg_plan.seed_base;
    if (tg_plan.attempt>0) tg_seed_words.push_back("try:"+to_string(tg_plan.attempt));
    tg_seed_ptrs.clear();
    for (auto& w : tg_seed_words) {
        tg_seed_ptrs.push_back(&w[0]);
    }
    tg_seed_ptrs.push_back(NULL);
    seed_argc=(int)tg_seed_words.size(); seed_argv=tg_seed_ptrs.data();
}
bool tg_is_try (const string& w) {
    return (w.compare(0,4,"try:")==0);
}
vector <string> tg_without_try (const vector <string>& w) {
    vector <string> res;
    for (auto& s : w) {
        if (tg_is_try(s)==false) res.push_back(s);
    }
    return res;
}

bool check_tests (int& argc, char**& argv, string& test_name, int& seed_argc, char**& seed_argv) {
    tg_plan=tg_plan_t();
    if (argc==1) {
#ifdef _WIN32
        bool terminal=(_isatty(_fileno(stdin))!=0);
#else
        bool terminal=(isatty(0)!=0);
#endif
        if (terminal==false) {
            // the command from stdin, the test to in.txt
            int cmd_argc;
            char** cmd_argv;
            testgen::register_test(cin,cmd_argc,cmd_argv);
            testgen::generate_test(cmd_argc,cmd_argv);
            ofstream fout("in.txt",ios::binary|ios::trunc);
            testgen::write_test(fout);
            fout.close();
            if (fout.fail()==true) {
                cerr << "Could not write in.txt!\n";
                exit(1);
            }
            exit(0);
        }
    }
    vector <string> args(argv,argv+argc);
    bool yes=false,next=false;
    // the options are before the test name
    while ((args.size()>1)&&(args[1].size()>1)&&(args[1][0]=='-')&&(isalpha((unsigned char)args[1][1])!=0)) {
        string opt=args[1];
        int mode=0;
        if (opt=="-y") yes=true;
        else if (opt=="-next") next=true;
        else if (opt=="-manual-seeds") mode=2;
        else if ((opt=="-auto-seeds")||((opt.compare(0,12,"-auto-seeds:")==0)&&(tg_is_number(opt.substr(12))==true))) {
            mode=1;
            if (opt.size()>11) tg_plan.max_tries=max(1,stoi(opt.substr(12)));
        }
        else {
            cout << "Unknown option " << opt << " (the options are -y, -auto-seeds, -auto-seeds:N, -next and -manual-seeds). Nothing was changed.\n";
            return false;
        }
        if (mode!=0) {
            if ((tg_plan.mode!=0)&&(tg_plan.mode!=mode)) {
                cout << "-auto-seeds and -manual-seeds can't be used together. Nothing was changed.\n";
                return false;
            }
            tg_plan.mode=mode;
        }
        args.erase(args.begin()+1);
    }
    if ((next==true)&&(tg_plan.mode!=1)) {
        cout << "-next is used only with -auto-seeds. Nothing was changed.\n";
        return false;
    }
    if (args.size()<2) {
        cout << "Usage: test_generator [-y] [-auto-seeds[:N] [-next] | -manual-seeds] <test name> <parameters...>\n";
        cout << "       test_generator < <file with a command>   (writes the test to in.txt)\n";
        return false;
    }
    if (isdigit((unsigned char)args[1][0])!=0) {
        int answer=tg_ask("The first argument should be the test name, but it is "+args[1]+". Is it really the test name?");
        if (answer==-1) return false;
        if (answer==0) {
            cout << "Test name: " << flush;
            string line;
            vector <string> w;
            if (getline(cin,line)) w=tg_words(line);
            if (w.size()!=1) {
                cout << "The test name must be one word. Nothing was changed.\n";
                return false;
            }
            args.insert(args.begin()+1,w[0]);
        }
    }
    test_name=args[1];
    int test_number=get_test_number(test_name);

    vector <string> params;
    string orig,given_try;
    for (unsigned int i=2; i<args.size(); i++) {
        if (args[i].compare(0,5,"orig:")==0) orig=args[i];
        else if (tg_is_try(args[i])==true) {
            if ((tg_is_number(args[i].substr(4))==false)||(stoi(args[i].substr(4))==0)) {
                cout << "try:T needs a positive number T, not " << args[i] << ". Nothing was changed.\n";
                return false;
            }
            given_try=args[i];
        }
        else params.push_back(args[i]);
    }
    if ((next==true)&&(given_try.empty()==false)) {
        cout << "-next and " << given_try << " can't be used together. Nothing was changed.\n";
        return false;
    }
    if ((orig.empty()==true)&&(test_number!=-1)) orig="orig:"+to_string(test_number);

    string program=args[0].substr(tg_name_start(args[0]));
    for (auto& c : program) {
        if (isspace((unsigned char)c)!=0) c='_';
    }
    if (program.empty()==true) program="test_generator";
    vector <string> record={program, test_name};
    record.insert(record.end(),params.begin(),params.end());
    if (orig.empty()==false) record.push_back(orig);

    // the first seed: the given try:T, the one after the last seed (-next) or none
    int start_try=(given_try.empty()==false?stoi(given_try.substr(4)):0);
    if (next==true) start_try=tg_read_last_seed()+1;
    if (start_try>0) {
        if (tg_plan.mode==0) {
            tg_plan.fixed_try=true;
            tg_plan.fixed_value=start_try;
            record.push_back("try:"+to_string(start_try));
        }
        else {
            tg_plan.first_attempt=tg_plan.attempt=start_try;
            cout << "Trying the seeds from try:" << start_try << " on.\n";
        }
    }

    tests_properties& props=tg_plan.props;
    props.read();
    map <int, vector <string>>& numbered=props.numbered;
    vector <string>* old=NULL;
    if (test_number!=-1) {
        auto it=numbered.find(test_number);
        if (it!=numbered.end()) old=&it->second;
    }
    else {
        for (auto& w : props.unnumbered) {
            if (w[1]==test_name) {
                old=&w;
                break;
            }
        }
    }
    // only try:T differs
    bool same_params=((old!=NULL)&&(tg_without_try(vector <string>(old->begin()+1,old->end()))==tg_without_try(vector <string>(record.begin()+1,record.end()))));
    auto confirm = [&] (const string& question) {
        if (yes==false) return tg_ask(question);
        cout << question << " (y/n) y [-y]\n";
        return 1;
    };
    if (old==NULL) {
        if (tg_file_exists(test_name)==true) {
            cout << test_name << " exists, but it isn't in tests_properties.txt.\n";
            if (confirm("Overwrite it?")!=1) {
                cout << "Nothing was changed.\n";
                return false;
            }
        }
        if (test_number!=-1) numbered[test_number]=record;
        else props.unnumbered.push_back(record);
    }
    else if ((vector <string>(old->begin()+1,old->end())==vector <string>(record.begin()+1,record.end()))||
             ((same_params==true)&&(tg_plan.mode!=0))) {
        cout << "Regenerating " << test_name << " with its recorded parameters.\n";
        *old=record;
    }
    else {
        cout << "tests_properties.txt already has\n  " << tg_join(*old) << "\nnew:\n  " << tg_join(record) << "\n";
        int answer=confirm("Overwrite it?");
        if (answer==-1) {
            cout << "Nothing was changed.\n";
            return false;
        }
        if (answer==1) {
            if ((*old)[1]!=test_name) cout << "Note: " << (*old)[1] << " will no longer be listed in tests_properties.txt.\n";
            *old=record;
        }
        else {
            if (test_number==-1) {
                cout << "Nothing was changed.\n";
                return false;
            }
            // only the tests up to the first free number move
            int top=test_number;
            while (numbered.count(top+1)>0) top++;
            string range=to_string(test_number)+(top>test_number?".."+to_string(top):"");
            if (tg_ask("Insert the new test as number "+to_string(test_number)+" and move test "+range+" one number up?")!=1) {
                cout << "Nothing was changed.\n";
                return false;
            }
            for (int i=top; i>=test_number; i--) {
                string from=numbered[i][1],to=change_test_number(from,i+1);
                if ((i==top)||(numbered[i+1][1]!=to)) {
                    for (const string& name : {to, change_extension(to,"sol")}) {
                        if (tg_file_exists(name)==true) {
                            cout << "Can't insert: " << name << " exists, but isn't in tests_properties.txt. Nothing was changed.\n";
                            return false;
                        }
                    }
                }
                tg_plan.renames.push_back({from, to});
                tg_plan.renames.push_back({change_extension(from,"sol"), change_extension(to,"sol")});
                numbered[i+1]=numbered[i];
                numbered[i+1][1]=to;
            }
            numbered[test_number]=record;
        }
    }
    tg_plan.test_name=test_name;
    tg_plan.ready=true;

    // the seed comes from the parameters, orig:N and try:T, not from the test name
    tg_plan.seed_base={args[0]};
    tg_plan.seed_base.insert(tg_plan.seed_base.end(),params.begin(),params.end());
    if (orig.empty()==false) tg_plan.seed_base.push_back(orig);
    if (tg_plan.fixed_try==true) tg_plan.seed_base.push_back("try:"+to_string(start_try));
    tg_set_seed(seed_argc,seed_argv);
    cout << "Starting to generate test " << test_name << "!" << endl ;
    return true;
}

// called after every generated test with good_test(): true - generate it again with the next seed,
// false - save this test; if no seed is chosen, the program ends without changes
bool another_seed (int& seed_argc, char**& seed_argv, bool good=true) {
    tg_plan_t& p=tg_plan;
    p.sampled=true;
    if (p.mode==0) {
        if (good==false) cout << "Warning: the test doesn't meet the condition (-auto-seeds would try other seeds).\n";
        return false;
    }
    auto seed_name = [] (int t) {
        return (t>0?"try:"+to_string(t):string("the first seed"));
    };
    string seed=seed_name(p.attempt);
    int tried=p.attempt-p.first_attempt+1;
    bool keep=good;
    if ((p.mode==2)&&(good==true)) {
        int answer=tg_ask("Keep the test with "+seed+"?");
        if (answer==-1) {
            cout << "No test was chosen. Nothing was changed.\n";
            exit(1);
        }
        keep=(answer==1);
    }
    if (keep==true) {
        if (p.mode==1) cout << "Using " << seed << " (" << tried << " seed" << (tried>1?"s":"") << " tried).\n";
        return false;
    }
    p.attempt++;
    if (tried>=p.max_tries) {
        cout << "No test was chosen out of " << tried << " seed" << (tried>1?"s":"") << " (" << seed_name(p.first_attempt);
        if (tried>1) cout << " to " << seed_name(p.attempt-1);
        cout << "). Nothing was changed.\n";
        if (p.mode==1) {
            cout << "The same command tries the same seeds again; with -next it goes on from try:" << p.attempt << ".\n";
            tg_write_last_seed(p.attempt-1);
        }
        exit(1);
    }
    tg_set_seed(seed_argc,seed_argv);
    return true;
}

// does the renames of an insert, writes the test and updates tests_properties.txt
bool save_test (const string& test) {
    if (tg_plan.ready==false) {
        cout << "save_test: check_tests has to be called first!\n";
        return false;
    }
    tg_plan.ready=false;
    const string& name=tg_plan.test_name;
    if ((tg_plan.mode!=0)&&(tg_plan.sampled==false)) {
        cout << "Warning: this generator doesn't try other seeds (main doesn't call another_seed), so -auto-seeds and -manual-seeds were ignored.\n";
    }

    int number=get_test_number(name);
    vector <string>* record=NULL;
    if (number!=-1) record=&tg_plan.props.numbered[number];
    else {
        for (auto& w : tg_plan.props.unnumbered) {
            if (w[1]==name) record=&w;
        }
    }
    // the chosen seed is recorded as try:T
    if ((tg_plan.fixed_try==false)&&(record!=NULL)) {
        *record=tg_without_try(*record);
        if (tg_plan.attempt>0) record->push_back("try:"+to_string(tg_plan.attempt));
    }
    // with WRITE_ONLY_COMMAND the test file gets only the command
    string content=test;
    if ((WRITE_ONLY_COMMAND==true)&&(record!=NULL)) content=tg_join(tests_properties::command(*record))+"\n";

    // through a temporary file, so nothing changes if writing fails
    string tmp=name+".tmp";
    ofstream fout(tmp,ios::binary|ios::trunc);
    fout << content;
    fout.close();
    if (fout.fail()==true) {
        remove(tmp.c_str());
        cout << "Could not write " << tmp << "! Nothing was changed.\n";
        return false;
    }
    vector <pair <string, string>> done;
    if (tg_move_files(tg_plan.renames,done)==false) {
        remove(tmp.c_str());
        return false;
    }
    if (tg_replace(tmp,name)==false) {
        tg_undo(done);
        remove(tmp.c_str());
        cout << "Could not write " << name << "! Nothing was changed.\n";
        return false;
    }
    string sol=change_extension(name,"sol");
    if ((tg_file_exists(sol)==true)&&(remove(sol.c_str())==0)) cout << "Removed the outdated " << sol << "\n";
    if (tg_plan.props.write()==false) cout << "Warning: the test was saved, but tests_properties.txt wasn't updated!\n";
    tg_write_last_seed(tg_plan.fixed_try==true?tg_plan.fixed_value:tg_plan.attempt);
    if (WRITE_ONLY_COMMAND==true) {
        ofstream full("in.txt",ios::binary|ios::trunc);
        full << test;
        full.close();
        if (full.fail()==true) cout << "Warning: could not write in.txt, so the .sol can't be written!\n";
    }
    return true;
}

// writes the .sol file with the solution
bool write_solution (const string& test_name, const string& solution) {
    string sol=change_extension(test_name,"sol");
    run_result res=run_solution(solution,tg_test_file(test_name),sol);
    if (res.started==false) {
        remove(sol.c_str());
        cout << "Could not run " << solution << ": " << res.status << "!\n";
        return false;
    }
    cout << solution << " working time: " << run_time_text(res) << endl ;
    if (res.ok==false) {
        remove(sol.c_str());
        cout << solution << " failed (" << res.status << "), so " << sol << " was not written!\n";
        return false;
    }
    cout << "Wrote " << sol << endl ;
    return true;
}
#endif
