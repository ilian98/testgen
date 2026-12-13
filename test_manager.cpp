/* the test manager for the tests in tests_properties.txt (see README.md); the .sol files move with their tests and
   the moved tests keep orig:N and try:T, so their commands still give the same tests; -y skips the question */
#include "testlib.h"
#include<iostream>
#include<string>
#include<vector>
#include<map>
#include<algorithm>
#include "run_solution.h"
#include "tests_properties.h"
using namespace std;

void usage () {
    cout << "Usage:\n"
         << "  test_manager sol <solution>                       - writes the .sol files of all recorded tests\n"
         << "  test_manager [-y] remove <a> [<b>]                - removes test a (or a..b) and renumbers the next tests\n"
         << "  test_manager [-y] shuffle <a-b> [<c-d>...] [words] - shuffles the tests inside each range\n"
         << "  test_manager [-y] order <tests...>                - puts the listed tests (numbers, a-b) in this order\n";
}
bool confirm (const string& question, bool yes) {
    if (yes==false) return (tg_ask(question)==1);
    cout << question << " (y/n) y [-y]\n";
    return true;
}

int write_solutions (const string& solution) {
    tests_properties props;
    if (props.read()==false) {
        cout << "Could not open tests_properties.txt!\n";
        return 1;
    }
    if (tg_file_exists(solution_path(solution))==false) {
        cout << "There is no solution " << solution_path(solution) << "!\n";
        return 1;
    }
    vector <string> names=props.names(),failed;
    double slowest=-1;
    string slowest_name;
    for (auto& name : names) {
        string sol=change_extension(name,"sol");
        if (tg_file_exists(name)==false) {
            cout << name << " is missing!\n";
            failed.push_back(name);
            continue;
        }
        // a test kept as its command (WRITE_ONLY_COMMAND) is generated into in.txt first
        string error,input=tg_full_test(name,error);
        if (input.empty()==true) {
            remove(sol.c_str());
            cout << sol << " was not written: " << error << "\n";
            failed.push_back(name);
            continue;
        }
        run_result res=run_solution(solution,input,sol);
        if ((res.started==false)||(res.ok==false)) {
            remove(sol.c_str());
            cout << sol << " was not written: " << (res.started==false?"":solution+" failed, ") << res.status << "\n";
            failed.push_back(name);
            continue;
        }
        cout << "Wrote " << sol << "  (" << run_time_text(res) << ")\n";
        double t=(res.cpu>=0?res.cpu:res.wall);
        if (t>slowest) {
            slowest=t;
            slowest_name=name;
        }
    }
    cout << "\n" << names.size()-failed.size() << " of " << names.size() << " .sol files written with " << solution << ".\n";
    if (slowest>=0) cout << "The slowest test: " << slowest_name << " (" << slowest << " s)\n";
    if (failed.empty()==false) {
        cout << "Failed:";
        for (auto& name : failed) {
            cout << " " << name;
        }
        cout << "\n";
        return 1;
    }
    return 0;
}

// the test and its .sol
vector <pair <string, string>> test_moves (const string& from, const string& to) {
    return {{from, to}, {change_extension(from,"sol"), change_extension(to,"sol")}};
}

int remove_tests (int a, int b, bool yes) {
    tests_properties props;
    if (props.read()==false) {
        cout << "Could not open tests_properties.txt!\n";
        return 1;
    }
    vector <string> gone;
    map <int, vector <string>> numbered;
    vector <pair <string, string>> moves;
    int shift=b-a+1;
    for (auto& t : props.numbered) {
        if (t.first<a) numbered[t.first]=t.second;
        else if (t.first<=b) gone.push_back(t.second[1]);
        else {
            vector <string> rec=t.second;
            rec[1]=change_test_number(rec[1],t.first-shift);
            for (auto& m : test_moves(t.second[1],rec[1])) {
                moves.push_back(m);
            }
            numbered[t.first-shift]=rec;
        }
    }
    if (gone.empty()==true) {
        cout << "No test between " << a << " and " << b << " is in tests_properties.txt. Nothing was changed.\n";
        return 1;
    }
    cout << "Removing:";
    for (auto& name : gone) {
        cout << " " << name;
    }
    cout << "\n";
    if (moves.empty()==false) cout << "and moving " << moves.size()/2 << " test(s) " << shift << " number(s) down, from " << moves[0].first << " to " << moves[0].second << "\n";
    if (confirm("Remove them?",yes)==false) {
        cout << "Nothing was changed.\n";
        return 1;
    }
    // the removed files are only renamed until the end, so everything can be undone
    vector <pair <string, string>> done;
    vector <string> deleted;
    for (auto& name : gone) {
        for (const string& file : {name, change_extension(name,"sol")}) {
            if (tg_file_exists(file)==false) continue;
            if (tg_rename(file,file+".tg_removed",done)==false) {
                tg_undo(done);
                cout << "Nothing was changed.\n";
                return 1;
            }
            deleted.push_back(file);
        }
    }
    props.numbered=numbered;
    if (tg_move_files(moves,done)==false) {
        tg_undo(done);
        return 1;
    }
    if (props.write()==false) {
        tg_undo(done);
        cout << "Nothing was changed.\n";
        return 1;
    }
    for (auto& file : deleted) {
        remove((file+".tg_removed").c_str());
        cout << "Deleted the removed " << file << "\n";
    }
    cout << "tests_properties.txt was updated.\n";
    return 0;
}

// a-b or a..b
bool parse_range (const string& w, int& a, int& b) {
    size_t pos=w.find("..");
    size_t len=2;
    if (pos==string::npos) {
        pos=w.find('-');
        len=1;
    }
    if (pos==string::npos) return false;
    string x=w.substr(0,pos),y=w.substr(pos+len);
    if ((tg_is_number(x)==false)||(tg_is_number(y)==false)) return false;
    a=stoi(x); b=stoi(y);
    return true;
}

// renumbers the tests (old -> new number) and updates tests_properties.txt
int renumber_tests (tests_properties& props, const map <int, int>& new_number, bool yes) {
    map <int, vector <string>> numbered=props.numbered;
    vector <pair <string, string>> moves;
    for (auto& t : new_number) {
        vector <string> rec=props.numbered[t.first];
        rec[1]=change_test_number(rec[1],t.second);
        for (auto& m : test_moves(props.numbered[t.first][1],rec[1])) {
            moves.push_back(m);
        }
        numbered[t.second]=rec;
    }
    int changed=0;
    for (unsigned int i=0; i<moves.size(); i+=2) {
        if (moves[i].first!=moves[i].second) {
            cout << "  " << moves[i].first << " -> " << moves[i].second << "\n";
            changed++;
        }
    }
    if (changed==0) {
        cout << "The order doesn't change. Nothing was changed.\n";
        return 0;
    }
    if (confirm("Rename these "+to_string(changed)+" tests?",yes)==false) {
        cout << "Nothing was changed.\n";
        return 1;
    }
    vector <pair <string, string>> done;
    props.numbered=numbered;
    if (tg_move_files(moves,done)==false) return 1;
    if (props.write()==false) {
        tg_undo(done);
        cout << "Nothing was changed.\n";
        return 1;
    }
    cout << "tests_properties.txt was updated.\n";
    return 0;
}

int order_tests (int argc, char** argv, bool yes) {
    vector <int> order;
    for (int i=1; i<argc; i++) {
        int a,b;
        if (tg_is_number(argv[i])==true) a=b=stoi(argv[i]);
        else if (parse_range(argv[i],a,b)==false) {
            cout << argv[i] << " is neither a test number nor a range a-b. Nothing was changed.\n";
            return 1;
        }
        for (int k=a; ; k+=(a<=b?1:-1)) {
            order.push_back(k);
            if (k==b) break;
        }
    }
    if (order.size()<2) {
        usage();
        return 1;
    }
    tests_properties props;
    if (props.read()==false) {
        cout << "Could not open tests_properties.txt!\n";
        return 1;
    }
    vector <int> places=order;
    sort(places.begin(),places.end());
    for (unsigned int i=0; i<places.size(); i++) {
        if ((i>0)&&(places[i]==places[i-1])) {
            cout << "Test " << places[i] << " is listed twice. Nothing was changed.\n";
            return 1;
        }
        if (props.numbered.count(places[i])==0) {
            cout << "Test " << places[i] << " is not in tests_properties.txt. Nothing was changed.\n";
            return 1;
        }
    }
    map <int, int> new_number;
    for (unsigned int i=0; i<order.size(); i++) {
        new_number[order[i]]=places[i];
    }
    return renumber_tests(props,new_number,yes);
}

int shuffle_tests (int argc, char** argv, bool yes) {
    vector <pair <int, int>> ranges;
    for (int i=1; i<argc; i++) {
        int a,b;
        if (parse_range(argv[i],a,b)==false) continue; // another word for the seed
        if (a>=b) {
            cout << "The range " << argv[i] << " must have a smaller first number. Nothing was changed.\n";
            return 1;
        }
        for (auto& r : ranges) {
            if ((a<=r.second)&&(r.first<=b)) {
                cout << "The ranges " << r.first << "-" << r.second << " and " << argv[i] << " overlap. Nothing was changed.\n";
                return 1;
            }
        }
        ranges.push_back({a, b});
    }
    if (ranges.empty()==true) {
        usage();
        return 1;
    }
    tests_properties props;
    if (props.read()==false) {
        cout << "Could not open tests_properties.txt!\n";
        return 1;
    }
    // all words choose the order (setSeed skips argv[0], which is "shuffle")
    testgen_testlib::rnd.setSeed(argc,argv);
    map <int, int> new_number;
    for (auto& r : ranges) {
        vector <int> nums;
        for (auto& t : props.numbered) {
            if ((t.first>=r.first)&&(t.first<=r.second)) nums.push_back(t.first);
        }
        if (nums.size()<2) {
            cout << "The range " << r.first << "-" << r.second << " has less than two recorded tests.\n";
            continue;
        }
        vector <int> p=testgen_testlib::rnd.perm((int)nums.size());
        for (int i=0; i<(int)nums.size(); i++) {
            new_number[nums[i]]=nums[p[i]];
        }
    }
    cout << "The order is chosen by: " << tg_join(vector <string>(argv+1,argv+argc)) << " (other words, e.g. seed:2, give another order)\n";
    return renumber_tests(props,new_number,yes);
}

int main (int argc, char** argv) {
    testgen_testlib::registerGen(argc,argv,1);
    int first=1;
    bool yes=false;
    if ((argc>first)&&(string(argv[first])=="-y")) {
        yes=true;
        first++;
    }
    if (argc<=first) {
        usage();
        return 1;
    }
    string command=argv[first];
    if (command=="sol") {
        if (argc!=first+2) {
            usage();
            return 1;
        }
        return write_solutions(argv[first+1]);
    }
    if (command=="remove") {
        if ((argc<first+2)||(argc>first+3)||(tg_is_number(argv[first+1])==false)||((argc==first+3)&&(tg_is_number(argv[first+2])==false))) {
            usage();
            return 1;
        }
        int a=stoi(argv[first+1]),b=(argc==first+3?stoi(argv[first+2]):a);
        if (a>b) {
            cout << "The first test must not be after the last one. Nothing was changed.\n";
            return 1;
        }
        return remove_tests(a,b,yes);
    }
    if (command=="shuffle") return shuffle_tests(argc-first,argv+first,yes);
    if (command=="order") return order_tests(argc-first,argv+first,yes);
    usage();
    return 1;
}
