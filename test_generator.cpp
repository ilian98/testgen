/* test generator uses minimized namespaced version of testlib.h: https://github.com/MikeMirzayanov/testlib/tree/93214ef6a94e3669f6a8ec452754169775eb5b07
   properties:
    - zero - value of n
    - ... */
#define WRITE_ONLY_COMMAND false // true - the input files keep only the commands of the tests
#include "generate_test.h"
#include "test_generator.h"
using namespace std;
int main (int argc, char** argv) {
    using namespace testgen_testlib;
    string test_name;
    int seed_argc;
    char** seed_argv;
    if (check_tests(argc,argv,test_name,seed_argc,seed_argv)==false) {
        registerGen(argc,argv,1);
        return 0;
    }
    string test;
    do {                                             // repeats only with -auto-seeds and -manual-seeds
        testgen::register_test(seed_argc,seed_argv); // sets the seed and leaves only the parameters
        testgen::generate_test(seed_argc,seed_argv);
        ostringstream fout;
        testgen::write_test(fout);
        test=fout.str();
    } while (another_seed(seed_argc,seed_argv,testgen::good_test()));
    if (save_test(test)==false) return 1;
    cout << "test successfully generated!!!" << endl ;

    write_solution(test_name,"task_100p");
    validate_test(test_name);
    return 0;
}
