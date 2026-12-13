#ifndef GENERATE_TEST_H
#define GENERATE_TEST_H
#include "testlib.h"
#include<iostream>
namespace testgen {
using namespace std;
void generate_test (int argc, char** argv) {
    using namespace testgen_testlib;
    ensuref(argc>=1,"The test generator needs more arguments!");
}
void write_test (ostream& fout) {
}
// the condition for -auto-seeds and -manual-seeds: only the tests for which it is true are kept
bool good_test () {
    return true;
}

/* ---- the same in every task ----
   register_test sets the random seed from the command of a test (<program> <parameters...> [orig:N] [try:T]) and
   leaves only the parameters in argc and argv; a grader does:
        testgen::register_test(cin,argc,argv); // the command from the input file
        testgen::generate_test(argc,argv);     // the test is in the variables of testgen
        ofstream fout("in.txt",ios::binary);
        testgen::write_test(fout); */
void register_test (int& argc, char**& argv) {
    static vector <string> words;
    static vector <char*> ptrs;
    auto point = [] () {
        ptrs.clear();
        for (auto& w : words) {
            ptrs.push_back(&w[0]);
        }
        ptrs.push_back(NULL);
    };
    vector <string> params;
    string orig,tr;
    for (int i=1; i<argc; i++) {
        string w=argv[i];
        if (w.compare(0,5,"orig:")==0) orig=w;
        else if (w.compare(0,4,"try:")==0) tr=w;
        else params.push_back(w);
    }
    words.assign(1,(argc>0?string(argv[0]):string("generator")));
    words.insert(words.end(),params.begin(),params.end());
    if (orig.empty()==false) words.push_back(orig);
    if (tr.empty()==false) words.push_back(tr);
    point();
    testgen_testlib::registerGen((int)words.size(),ptrs.data(),1);
    if (argc<1) testgen_testlib::quitf(testgen_testlib::_fail,"The command of the test is empty!");
    words=params;
    point();
    argc=(int)words.size(); argv=ptrs.data();
}
// the command from a stream
void register_test (istream& in, int& argc, char**& argv) {
    static vector <string> words;
    static vector <char*> ptrs;
    words.assign(istream_iterator <string>(in),istream_iterator <string>());
    ptrs.clear();
    for (auto& w : words) {
        ptrs.push_back(&w[0]);
    }
    ptrs.push_back(NULL);
    argc=(int)words.size(); argv=ptrs.data();
    register_test(argc,argv);
}
} // namespace testgen
#endif
