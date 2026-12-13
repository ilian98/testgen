# testgen

Tools for preparing the tests of a competitive programming task, the same on Windows (MinGW / CodeBlocks) and Linux:

- a test generator that records the command of every test, so each test can be reproduced;
- seed search: automatic until a condition holds, or approving the seeds by hand;
- command-only tests: the input files keep only the commands and a grader generates the tests;
- a validator, a checker that runs solutions on the tests, and a test manager that writes the `.sol` files and removes, reorders or shuffles tests.

## Layout

```
task/
├── testgen/     this folder; the tools are run from here
├── tests/       task.01.in, task.01.sol, ...
└── solutions/   task_100p.exe (Windows) / task_100p (Linux)
```

Solutions read stdin, write stdout and get the argument `times.txt`.

| File | |
|---|---|
| `generate_test.h` | per task: the generation of the tests; a grader needs only this file and `testlib.h` |
| `test_generator.cpp` | per task: the description of the parameters and `main` |
| `test_validator.cpp` | per task: checks the format and the constraints of a test |
| `checker_tgen.cpp` | per task: the list of solutions and the comparison of the outputs |
| `test_generator.h` | the generator's bookkeeping |
| `tests_properties.h` | test names, `tests_properties.txt`, safe renames |
| `run_solution.h` | runs programs and reports their exit code and times |
| `checker_tgen.h` | the checker's arguments |
| `test_manager.cpp` | the test manager |
| `testlib.h` | a reduced testlib |

Build with C++17 or newer, e.g. `g++ -std=c++17 -O2 test_generator.cpp -o test_generator`. The examples are for Windows; on Linux run `./test_generator` with `/` in the paths.

## Test generator

```
test_generator [-y] [-auto-seeds[:N] [-next] | -manual-seeds] <test name> <parameters...> [orig:N] [try:T]
test_generator ..\tests\task.05.in 1000 0 1000000 0
```

The generator writes the test, records its command in `tests_properties.txt`, writes the `.sol` with the reference solution and runs the validator. Nothing changes until the test is generated, and a failed step is undone.

`tests_properties.txt` has the command of test *k* on line *k*+1, then an empty line and the tests without a number (a test is numbered when it is named like `task.05.in`):

```

test_generator ..\tests\task.01.in 10 0 100 0 orig:1
test_generator ..\tests\task.02.in 1000 0 1000000 2 orig:2 try:4

test_generator ..\tests\task.sample.in 5 0 9 0
```

A recorded command regenerates its test without questions. With other parameters the generator asks whether to overwrite the test, and if not, offers to insert it and move the next tests up. `-y` answers "yes".

### Seeds

The seed comes from the parameters, `orig:N` and `try:T`, not from the test name. `orig:N` is added automatically: the number of the test when it was first generated, so a renumbered test stays the same. `try:T` selects another seed. Tests are byte-identical on Windows and Linux.

- `-auto-seeds` tries `try:1`, `try:2`, ... until `good_test()` is true, at most 1000 (or *N* with `-auto-seeds:N`). With `-next` it starts after the last tried seed, kept in `last_seed.txt`.
- `-manual-seeds` asks for every seed whether to keep the test.

Both start from `try:T` when it is given, and the chosen seed is recorded as `try:T`.

### generate_test.h

- `generate_test(argc, argv)` gets the parameters and generates the test into variables of the namespace. It runs again for every tried seed, so it has to start from a clean state.
- `write_test(out)` writes the test in the input format.
- `good_test()` is the condition for `-auto-seeds` and `-manual-seeds`.
- `register_test` is the same in every task: it sets the seed from a test's command and leaves only the parameters in `argc` and `argv`.

Everything in `generate_test.h`, including the task's own variables and functions, is inside `namespace testgen`, so a grader compiled together with a contestant's program adds no names to it.

### Command-only tests

With `#define WRITE_ONLY_COMMAND true` in `test_generator.cpp`, an input file keeps only the command of the test, e.g. `test_generator 1000 0 1000000 0 orig:5 try:2`, and the test goes to `in.txt`. A grader generates it with only `generate_test.h` and `testlib.h`:

```cpp
#include<fstream>
#include "generate_test.h"
int main () {
    using namespace std;                   // inside main, so it doesn't reach the contestant's code
    int argc;
    char** argv;
    testgen::register_test(cin,argc,argv); // the command from the input file
    testgen::generate_test(argc,argv);     // the test is in the variables of testgen
    ofstream fout("in.txt",ios::binary);
    testgen::write_test(fout);
}
```

`testgen::register_test(argc,argv)` takes the command from the arguments instead. Locally, `test_generator < task.05.in` does the same, and the checker and the test manager generate such files into `in.txt` by themselves.

## Validator

`test_validator <test>` reads the test strictly with testlib and prints FAIL with the reason, or what it found (e.g. the subtask).

## Checker

```
checker_tgen 0 <input> <output> [answer]   checks the output (the answer defaults to the input's .sol)
checker_tgen x <input>                     writes the input's .sol with solution x
checker_tgen x <input> <output> [answer]   runs solution x into the output and checks it
```

*x* counts from 1 in the `solutions` list of `checker_tgen.cpp`, and `<input>` can be a test number (`001`, `01` or `1`). The checker prints the solution's times and reports a crash or a non-zero exit code; a failed `.sol` is deleted.

`checker_tgen.cpp` first calls `check_arguments(argc,argv,inp,out,ans,solutions,"")`, which fills in the missing file names, runs the solution and opens `inp`, `out` and `ans`; the comparison after it is the task's own. A non-empty last argument is put before the solution's command, which then runs through the shell. `output_message(points, message)` prints the result and exits.

## Test manager

```
test_manager sol <solution>                         writes all .sol files with the solution
test_manager [-y] remove <a> [<b>]                  removes test a (or a..b) and moves the next tests down
test_manager [-y] shuffle <a-b> [<c-d>...] [words]  shuffles the tests in each range
test_manager [-y] order <tests...>                  puts the tests in the given order
```

- `shuffle` gives the same order for the same command; other words (e.g. `seed:2`) give another one.
- `order 5 3` swaps tests 3 and 5, `order 7-10 1-6` moves 7-10 to the front and `order 10-1` reverses 1-10.
- `remove`, `shuffle` and `order` ask first (`-y` skips that) and move the `.sol` files with the tests. The moved tests keep `orig:N` and `try:T`, so their commands still give the same tests. Other files are never overwritten, and a failure undoes everything.

## testlib

`testlib.h` is [testlib](https://github.com/MikeMirzayanov/testlib) 0.9.52 by Mike Mirzayanov, reduced and put inside `namespace testgen_testlib`. It keeps `registerGen`, `shuffle`, all of `rnd`, `registerValidation`, `inf.readInt`, `readChar`, `readSpace`, `readEoln`, `readEof`, `ensuref`, `quit` and `quitf`, with the same random values as the original. A line ends with `\n` on every platform. On Linux it includes only standard headers, so it doesn't add names like `link` or `read` to a contestant's program. Copy anything else you need from the original into the namespace.
