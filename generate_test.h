#ifndef GENERATE_TEST_H
#define GENERATE_TEST_H
// the generation of the tests (the parameters are described in test_generator.cpp); a grader needs only this file and
// testlib.h; everything is inside namespace testgen, so it adds no names to a contestant's program compiled with it
#include "testlib.h"
#include<iostream>
#include<fstream>
#include<sstream>
#include<string>
#include<vector>
#include<iterator>
#include<unordered_set>
#include<unordered_map>
#include<algorithm>
#include<queue>
#include<set>
namespace testgen {
/* ---- the same in every task ----
   register_test sets the random seed from the command of a test (<program> <parameters...> [orig:N] [try:T]) and
   leaves only the parameters in argc and argv; a grader does:
        testgen::register_test(std::cin,argc,argv); // the command from the input file
        testgen::generate_test(argc,argv);          // the test is in the variables of testgen
        std::ofstream fout("in.txt",std::ios::binary);
        testgen::write_test(fout); */
void register_test (int& argc, char**& argv) {
    static std::vector <std::string> words;
    static std::vector <char*> ptrs;
    auto point = [] () {
        ptrs.clear();
        for (auto& w : words) {
            ptrs.push_back(&w[0]);
        }
        ptrs.push_back(NULL);
    };
    std::vector <std::string> params;
    std::string orig,tr;
    for (int i=1; i<argc; i++) {
        std::string w=argv[i];
        if (w.compare(0,5,"orig:")==0) orig=w;
        else if (w.compare(0,4,"try:")==0) tr=w;
        else params.push_back(w);
    }
    words.assign(1,(argc>0?std::string(argv[0]):std::string("generator")));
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
void register_test (std::istream& in, int& argc, char**& argv) {
    static std::vector <std::string> words;
    static std::vector <char*> ptrs;
    words.assign(std::istream_iterator <std::string>(in),std::istream_iterator <std::string>());
    ptrs.clear();
    for (auto& w : words) {
        ptrs.push_back(&w[0]);
    }
    ptrs.push_back(NULL);
    argc=(int)words.size(); argv=ptrs.data();
    register_test(argc,argv);
}
/* ---- the generation of the task ---- */
using namespace std;
// generates the test for the parameters in argv into variables of testgen; it runs again for every tried seed,
// so it has to start from a clean state
void generate_test (int argc, char** argv) {
    using namespace testgen_testlib;
    ensuref(argc>=1,"The test generator needs more arguments!");
}
// writes the test in the input format
void write_test (ostream& fout) {
}
// the condition for -auto-seeds and -manual-seeds: only the tests for which it is true are kept
bool good_test () {
    return true;
}
} // namespace testgen
#endif
