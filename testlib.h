/*
 * Copyright (c) 2005-2026
 *
 * Mike Mirzayanov
 *
 * This material is provided "as is", with absolutely no warranty expressed
 * or implied. Any use is at your own risk.
 *
 * Permission to use or copy this software for any purpose is hereby granted
 * without fee, provided the above notices are retained on all copies.
 * Permission to modify the code and to distribute modified code is granted,
 * provided the above notices are retained, and a notice that the code was
 * modified is included with the above copyright notice.
 *
 * MODIFIED: testlib 0.9.52 (https://github.com/MikeMirzayanov/testlib), reduced and put inside namespace
 * testgen_testlib. Kept: registerGen, shuffle, all of rnd (with patterns), registerValidation, all the reads
 * of inf, ensuref, quit and quitf. The random values and the messages are the same as in the original.
 * A line ends with "\n" on every platform (the original expects "\r\n" on Windows), and readLongs with
 * unsigned bounds, which the original only declares, works.
 */
#ifndef _TESTLIB_H_
#define _TESTLIB_H_

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <climits>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include <set>
#include <iterator>
#include <algorithm>
#include <exception>
#include <type_traits>

#if defined(_MSC_VER)
#   define TESTLIB_NORETURN __declspec(noreturn)
#   define TESTLIB_PRINTF(fmt, args)
#elif defined(__GNUC__)
#   define TESTLIB_NORETURN __attribute__ ((noreturn))
#   define TESTLIB_PRINTF(fmt, args) __attribute__ ((format (printf, fmt, args)))
#else
#   define TESTLIB_NORETURN
#   define TESTLIB_PRINTF(fmt, args)
#endif

namespace testgen_testlib {
using namespace std;

/* Only the system functions testlib uses, declared as in the system headers, instead of including <unistd.h>
   (or <windows.h>, <io.h> and <fcntl.h>), so their other names (link, read, close, ...) don't get into the programs. */
#ifdef _WIN32
extern "C" {
__declspec(dllimport) int __cdecl _setmode(int, int);
__declspec(dllimport) void *__stdcall GetStdHandle(unsigned long);
__declspec(dllimport) int __stdcall SetConsoleTextAttribute(void *, unsigned short);
}
#else
extern "C" int isatty(int) noexcept;
#endif

const char LF = 10;
const char CR = 13;
const char TAB = 9;
const char SPACE = ' ';
const int EOFC = -1;

enum TMode {
    _input, _output, _answer
};

enum TResult {
    _ok = 0,
    _wa = 1,
    _pe = 2,
    _fail = 3,
    _unexpected_eof = 8
};

enum TTestlibMode {
    _unknown, _validator, _generator
};

TTestlibMode testlibMode = _unknown;

const long long __TESTLIB_LONGLONG_MAX = 9223372036854775807LL;

TESTLIB_NORETURN void quit(TResult result, const string &msg);

TESTLIB_NORETURN static void __testlib_fail(const string &message) {
    quit(_fail, message);
}

static string __testlib_vformat(const char *fmt, va_list ap) {
    va_list copy;
    va_copy(copy, ap);
    int size = vsnprintf(NULL, 0, fmt, copy);
    va_end(copy);
    if (size < 0)
        return fmt;
    vector<char> buffer(size + 1);
    vsnprintf(&buffer[0], buffer.size(), fmt, ap);
    return string(&buffer[0], size);
}

TESTLIB_PRINTF(1, 2)
string testlib_format_(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    string result = __testlib_vformat(fmt, ap);
    va_end(ap);
    return result;
}

template<typename T>
static inline T __testlib_min(const T &_a, const T &_b) {
    return _a < _b ? _a : _b;
}

template<typename T>
static inline T __testlib_max(const T &_a, const T &_b) {
    return _a > _b ? _a : _b;
}

template<typename T>
static inline T __testlib_crop(T _value, T _a, T _b) {
    return __testlib_min(__testlib_max(_value, _a), --_b);
}

static inline double __testlib_crop(double value, double a, double b) {
    value = __testlib_min(__testlib_max(value, a), b);
    if (value >= b)
        value = nexttoward(b, a);
    return value;
}

/* A number as text, as the original writes it: integers in full, floating-point numbers with 6 significant digits. */
template<typename T>
static string vtos(const T &value) {
    if (!is_floating_point<T>::value)
        return to_string(value);
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%g", double(value));
    return buffer;
}

/* Prints big round numbers (signed or unsigned) as powers of ten in messages. */
template<typename T>
static string toHumanReadableString(const T &n) {
    if (n == 0)
        return "0";
    int trailingZeroCount = 0;
    T rest = n;
    while (rest % 10 == 0)
        rest /= 10, trailingZeroCount++;
    if (trailingZeroCount >= 7) {
        if (rest == 1)
            return "10^" + to_string(trailingZeroCount);
        else if (rest == T(-1))
            return "-10^" + to_string(trailingZeroCount);
        else
            return to_string(rest) + "*10^" + to_string(trailingZeroCount);
    }
    return to_string(n);
}

static bool __testlib_prelimIsNaN(double r) {
    volatile double ra = r;
    return ((ra != ra) == true) && ((ra == ra) == false) && ((1.0 > ra) == false) && ((1.0 < ra) == false);
}

static bool __testlib_isNaN(double r) {
    static_assert(sizeof(double) == sizeof(long long), "testlib needs 64-bit doubles");
    volatile double ra = r;
    long long llr1, llr2;
    memcpy((void *) &llr1, (void *) &ra, sizeof(double));
    ra = -ra;
    memcpy((void *) &llr2, (void *) &ra, sizeof(double));
    long long llnan = 0xFFF8000000000000LL;
    return __testlib_prelimIsNaN(r) || llnan == llr1 || llnan == llr2;
}

static bool __testlib_isInfinite(double r) {
    volatile double ra = r;
    return (ra > 1E300 || ra < -1E300);
}

/* Switches stdin/stdout/stderr to binary mode on Windows, so "\r" is never added or removed. */
static void __testlib_set_binary(FILE *file) {
#ifdef _WIN32
    if (NULL != file)
        _setmode(_fileno(file), 0x8000); // _O_BINARY
#else
    (void) file;
#endif
}

/*
 * Very simple regex-like pattern.
 * It used for two purposes: validation and generation.
 *
 * For example, pattern("[a-z]{1,5}").next(rnd) will return
 * random string from lowercase latin letters with length
 * from 1 to 5. It is easier to call rnd.next("[a-z]{1,5}")
 * for the same effect.
 *
 * Another samples:
 * "mike|john" will generate (match) "mike" or "john";
 * "-?[1-9][0-9]{0,3}" will generate (match) non-zero integers from -9999 to 9999;
 * "id-([ac]|b{2})" will generate (match) "id-a", "id-bb", "id-c";
 * "[^0-9]*" will match sequences (empty or non-empty) without digits, you can't
 * use it for generations.
 *
 * You can't use pattern for generation if it contains meta-symbol '*'. Also it
 * is not recommended to use it for char-sets with meta-symbol '^' like [^a-z].
 *
 * For matching very simple greedy algorithm is used. For example, pattern
 * "[0-9]?1" will not match "1", because of greedy nature of matching.
 * Alternations (meta-symbols "|") are processed with brute-force algorithm, so
 * do not use many alternations in one expression.
 *
 * If you want to use one expression many times it is better to compile it into
 * a single pattern like "pattern p("[a-z]+")". Later you can use
 * "p.matches(string s)" or "p.next(random_t& rd)" to check matching or generate
 * new string by pattern.
 *
 * Simpler way to read token and check it for pattern matching is "inf.readToken("[a-z]+")".
 *
 * All spaces are ignored in regex, unless escaped with \. For example, ouf.readLine("NO SOLUTION")
 * will expect "NOSOLUTION", the correct call should be ouf.readLine("NO\\ SOLUTION") or
 * ouf.readLine(R"(NO\ SOLUTION)") if you prefer raw string literals from C++11.
 */
class random_t;

class pattern {
public:
    /* Create pattern instance by string. */
    pattern(string ptrn);

    /* Generate new string by pattern and given random_t. */
    string next(random_t &rnd) const;

    /* Checks if given string match the pattern. */
    bool matches(const string &str) const;

    /* Returns source string of the pattern. */
    string src() const;

private:
    bool matches(const string &str, size_t pos) const;

    string s;
    vector<pattern> children;
    vector<char> chars;
    int from;
    int to;
};

/*
 * Use random_t instances to generate random values.
 * Testlib defines global variable "rnd" of random_t class.
 * Use registerGen(argc, argv, 1) to setup random_t seed by command line.
 */
class random_t {
private:
    unsigned long long seed;
    static const unsigned long long multiplier;
    static const unsigned long long addend;
    static const unsigned long long mask;
    static const int lim;

    long long nextBits(int bits) {
        if (bits <= 48) {
            seed = (seed * multiplier + addend) & mask;
            return (long long) (seed >> (48 - bits));
        } else {
            if (bits > 63)
                __testlib_fail("random_t::nextBits(int bits): n must be less than 64");

            int lowerBitCount = (random_t::version == 0 ? 31 : 32);

            long long left = (nextBits(31) << 32);
            long long right = nextBits(lowerBitCount);

            return left ^ right;
        }
    }

public:
    static int version;

    /* New random_t with fixed seed. */
    random_t()
            : seed(3905348978240129619LL) {
    }

    /* Sets seed by command line. */
    void setSeed(int argc, char *argv[]) {
        seed = 3905348978240129619LL;
        for (int i = 1; i < argc; i++) {
            size_t le = strlen(argv[i]);
            for (size_t j = 0; j < le; j++)
                seed = seed * multiplier + (unsigned int) (argv[i][j]) + addend;
            seed += multiplier / addend;
        }

        seed = seed & mask;
    }

    /* Sets seed by given value. */
    void setSeed(long long _seed) {
        seed = (unsigned long long) _seed;
        seed = (seed ^ multiplier) & mask;
    }

    /* Random string value by given pattern (see pattern documentation). */
    string next(const string &ptrn) {
        pattern p(ptrn);
        return p.next(*this);
    }

    /* Random value in range [0, n-1]. */
    int next(int n) {
        if (n <= 0)
            __testlib_fail("random_t::next(int n): n must be positive");

        if ((n & -n) == n)  // n is a power of 2
            return (int) ((n * (long long) nextBits(31)) >> 31);

        const long long limit = INT_MAX / n * n;

        long long bits;
        do {
            bits = nextBits(31);
        } while (bits >= limit);

        return int(bits % n);
    }

    /* Random value in range [0, n-1]. */
    unsigned int next(unsigned int n) {
        if (n >= INT_MAX)
            __testlib_fail("random_t::next(unsigned int n): n must be less INT_MAX");
        return (unsigned int) next(int(n));
    }

    /* Random value in range [0, n-1]. */
    long long next(long long n) {
        if (n <= 0)
            __testlib_fail("random_t::next(long long n): n must be positive");

        const long long limit = __TESTLIB_LONGLONG_MAX / n * n;

        long long bits;
        do {
            bits = nextBits(63);
        } while (bits >= limit);

        return bits % n;
    }

    /* Random value in range [0, n-1]. */
    unsigned long long next(unsigned long long n) {
        if (n >= (unsigned long long) (__TESTLIB_LONGLONG_MAX))
            __testlib_fail("random_t::next(unsigned long long n): n must be less LONGLONG_MAX");
        return (unsigned long long) next((long long) (n));
    }

    /* Random value in range [0, n-1]. */
    long next(long n) {
        return (long) next((long long) (n));
    }

    /* Random value in range [0, n-1]. */
    unsigned long next(unsigned long n) {
        if (n >= (unsigned long) (LONG_MAX))
            __testlib_fail("random_t::next(unsigned long n): n must be less LONG_MAX");
        return (unsigned long) next((unsigned long long) (n));
    }

    /* Returns random value in range [from,to]. */
    int next(int from, int to) {
        return int(next((long long) to - from + 1) + from);
    }

    /* Returns random value in range [from,to]. */
    unsigned int next(unsigned int from, unsigned int to) {
        return (unsigned int) (next((long long) to - from + 1) + from);
    }

    /* Returns random value in range [from,to]. */
    long long next(long long from, long long to) {
        return next(to - from + 1) + from;
    }

    /* Returns random value in range [from,to]. */
    unsigned long long next(unsigned long long from, unsigned long long to) {
        if (from > to)
            __testlib_fail("random_t::next(unsigned long long from, unsigned long long to): from can't not exceed to");
        return next(to - from + 1) + from;
    }

    /* Returns random value in range [from,to]. */
    long next(long from, long to) {
        return next(to - from + 1) + from;
    }

    /* Returns random value in range [from,to]. */
    unsigned long next(unsigned long from, unsigned long to) {
        if (from > to)
            __testlib_fail("random_t::next(unsigned long from, unsigned long to): from can't not exceed to");
        return next(to - from + 1) + from;
    }

    /* Random double value in range [0, 1). */
    double next() {
        long long left = ((long long) (nextBits(26)) << 27);
        long long right = nextBits(27);
        return __testlib_crop((double) (left + right) / (double) (1LL << 53), 0.0, 1.0);
    }

    /* Random double value in range [0, n). */
    double next(double n) {
        if (n <= 0.0)
            __testlib_fail("random_t::next(double): n should be positive");
        return __testlib_crop(n * next(), 0.0, n);
    }

    /* Random double value in range [from, to). */
    double next(double from, double to) {
        if (from >= to)
            __testlib_fail("random_t::next(double from, double to): from should be strictly less than to");
        return next(to - from) + from;
    }

    /* Returns random element from container. */
    template<typename Container>
    typename Container::value_type any(const Container &_c) {
        int _size = int(_c.size());
        if (_size <= 0)
            __testlib_fail("random_t::any(const Container& c): c.size() must be positive");
        typename Container::const_iterator _it = _c.begin();
        advance(_it, next(_size));
        return *_it;
    }

    /* Returns random element from iterator range. */
    template<typename Iter>
    typename Iter::value_type any(const Iter &_begin, const Iter &_end) {
        int _size = static_cast<int>(distance(_begin, _end));
        if (_size <= 0)
            __testlib_fail("random_t::any(const Iter& begin, const Iter& end): range must have positive length");
        Iter _it = _begin;
        advance(_it, next(_size));
        return *_it;
    }

    /* Random string value by given pattern (see pattern documentation). */
#ifdef __GNUC__
    __attribute__ ((format (printf, 2, 3)))
#endif
    string next(const char *format, ...) {
        va_list ap;
        va_start(ap, format);
        string ptrn = __testlib_vformat(format, ap);
        va_end(ap);
        return next(ptrn);
    }

    /*
     * Weighted next. If type == 0 than it is usual "next()".
     *
     * If type = 1, than it returns "max(next(), next())"
     * (the number of "max" functions equals to "type").
     *
     * If type < 0, than "max" function replaces with "min".
     */
    int wnext(int n, int type) {
        if (n <= 0)
            __testlib_fail("random_t::wnext(int n, int type): n must be positive");

        if (abs(type) < random_t::lim) {
            int result = next(n);

            for (int i = 0; i < +type; i++)
                result = __testlib_max(result, next(n));

            for (int i = 0; i < -type; i++)
                result = __testlib_min(result, next(n));

            return result;
        } else {
            double p;

            if (type > 0)
                p = pow(next() + 0.0, 1.0 / (type + 1));
            else
                p = 1 - pow(next() + 0.0, 1.0 / (-type + 1));

            return __testlib_crop((int) (double(n) * p), 0, n);
        }
    }

    /* See wnext(int, int). It uses the same algorithms. */
    long long wnext(long long n, int type) {
        if (n <= 0)
            __testlib_fail("random_t::wnext(long long n, int type): n must be positive");

        if (abs(type) < random_t::lim) {
            long long result = next(n);

            for (int i = 0; i < +type; i++)
                result = __testlib_max(result, next(n));

            for (int i = 0; i < -type; i++)
                result = __testlib_min(result, next(n));

            return result;
        } else {
            double p;

            if (type > 0)
                p = pow(next() + 0.0, 1.0 / (type + 1));
            else
                p = 1 - pow(next() + 0.0, 1.0 / (-type + 1));

            return __testlib_crop((long long) (double(n) * p), 0LL, n);
        }
    }

    /* See wnext(int, int). It uses the same algorithms. */
    unsigned int wnext(unsigned int n, int type) {
        if (n >= INT_MAX)
            __testlib_fail("random_t::wnext(unsigned int n, int type): n must be less INT_MAX");
        return (unsigned int) wnext(int(n), type);
    }

    /* See wnext(int, int). It uses the same algorithms. */
    unsigned long long wnext(unsigned long long n, int type) {
        if (n >= (unsigned long long) (__TESTLIB_LONGLONG_MAX))
            __testlib_fail("random_t::wnext(unsigned long long n, int type): n must be less LONGLONG_MAX");

        return (unsigned long long) wnext((long long) (n), type);
    }

    /* See wnext(int, int). It uses the same algorithms. */
    long wnext(long n, int type) {
        return (long) wnext((long long) (n), type);
    }

    /* See wnext(int, int). It uses the same algorithms. */
    unsigned long wnext(unsigned long n, int type) {
        if (n >= (unsigned long) (LONG_MAX))
            __testlib_fail("random_t::wnext(unsigned long n, int type): n must be less LONG_MAX");

        return (unsigned long) wnext((unsigned long long) (n), type);
    }

    /* Returns weighted random value in range [from, to]. */
    int wnext(int from, int to, int type) {
        if (from > to)
            __testlib_fail("random_t::wnext(int from, int to, int type): from can't not exceed to");
        return wnext(to - from + 1, type) + from;
    }

    /* Returns weighted random value in range [from, to]. */
    int wnext(unsigned int from, unsigned int to, int type) {
        if (from > to)
            __testlib_fail("random_t::wnext(unsigned int from, unsigned int to, int type): from can't not exceed to");
        return int(wnext(to - from + 1, type) + from);
    }

    /* Returns weighted random value in range [from, to]. */
    long long wnext(long long from, long long to, int type) {
        if (from > to)
            __testlib_fail("random_t::wnext(long long from, long long to, int type): from can't not exceed to");
        return wnext(to - from + 1, type) + from;
    }

    /* Returns weighted random value in range [from, to]. */
    unsigned long long wnext(unsigned long long from, unsigned long long to, int type) {
        if (from > to)
            __testlib_fail(
                    "random_t::wnext(unsigned long long from, unsigned long long to, int type): from can't not exceed to");
        return wnext(to - from + 1, type) + from;
    }

    /* Returns weighted random value in range [from, to]. */
    long wnext(long from, long to, int type) {
        if (from > to)
            __testlib_fail("random_t::wnext(long from, long to, int type): from can't not exceed to");
        return wnext(to - from + 1, type) + from;
    }

    /* Returns weighted random value in range [from, to]. */
    unsigned long wnext(unsigned long from, unsigned long to, int type) {
        if (from > to)
            __testlib_fail("random_t::wnext(unsigned long from, unsigned long to, int type): from can't not exceed to");
        return wnext(to - from + 1, type) + from;
    }

    /* Returns value in [0, n). See wnext(int, int). It uses the same algorithms. */
    double wnext(double n, int type) {
        if (n <= 0)
            __testlib_fail("random_t::wnext(double n, int type): n must be positive");

        if (abs(type) < random_t::lim) {
            double result = next();

            for (int i = 0; i < +type; i++)
                result = __testlib_max(result, next());

            for (int i = 0; i < -type; i++)
                result = __testlib_min(result, next());

            return n * result;
        } else {
            double p;

            if (type > 0)
                p = pow(next() + 0.0, 1.0 / (type + 1));
            else
                p = 1 - pow(next() + 0.0, 1.0 / (-type + 1));

            return __testlib_crop(n * p, 0.0, n);
        }
    }

    /* Returns value in [0, 1). See wnext(int, int). It uses the same algorithms. */
    double wnext(int type) {
        return wnext(1.0, type);
    }

    /* Returns weighted random double value in range [from, to). */
    double wnext(double from, double to, int type) {
        if (from >= to)
            __testlib_fail("random_t::wnext(double from, double to, int type): from should be strictly less than to");
        return wnext(to - from, type) + from;
    }

    /* Returns weighted random element from container. */
    template<typename Container>
    typename Container::value_type wany(const Container &_c, int _type) {
        int _size = int(_c.size());
        if (_size <= 0)
            __testlib_fail("random_t::wany(const Container& c, int type): c.size() must be positive");
        typename Container::const_iterator _it = _c.begin();
        advance(_it, wnext(_size, _type));
        return *_it;
    }

    /* Returns weighted random element from iterator range. */
    template<typename Iter>
    typename Iter::value_type wany(const Iter &_begin, const Iter &_end, int _type) {
        int _size = static_cast<int>(distance(_begin, _end));
        if (_size <= 0)
            __testlib_fail(
                    "random_t::any(const Iter& begin, const Iter& end, int type): range must have positive length");
        Iter _it = _begin;
        advance(_it, wnext(_size, _type));
        return *_it;
    }

    /* Returns random permutation of the given size (values are between `first` and `first`+size-1)*/
    template<typename T, typename E>
    vector<E> perm(T _size, E _first) {
        if (_size < 0)
            __testlib_fail("random_t::perm(T size, E first = 0): size must non-negative");
        else if (_size == 0)
            return vector<E>();
        vector<E> _p(_size);
        E _current = _first;
        for (T _i = 0; _i < _size; _i++)
            _p[_i] = _current++;
        if (_size > 1)
            for (T _i = 1; _i < _size; _i++)
                swap(_p[_i], _p[next(_i + 1)]);
        return _p;
    }

    /* Returns random permutation of the given size (values are between 0 and size-1)*/
    template<typename T>
    vector<T> perm(T _size) {
        return perm(_size, T(0));
    }

    /* Returns `size` unordered (unsorted) distinct numbers between `from` and `to`. */
    template<typename T>
    vector<T> distinct(int _size, T _from, T _to) {
        vector<T> _result;
        if (_size == 0)
            return _result;

        if (_from > _to)
            __testlib_fail("random_t::distinct expected from <= to");

        if (_size < 0)
            __testlib_fail("random_t::distinct expected size >= 0");

        uint64_t _n = _to - _from + 1;
        if (uint64_t(_size) > _n)
            __testlib_fail("random_t::distinct expected size <= to - from + 1");

        double _expected = 0.0;
        for (int _i = 1; _i <= _size; _i++)
            _expected += double(_n) / double(_n - _i + 1);

        if (_expected < double(_n)) {
            set<T> _vals;
            while (int(_vals.size()) < _size) {
                T _x = T(next(_from, _to));
                if (_vals.insert(_x).second)
                    _result.push_back(_x);
            }
        } else {
            if (_n > 1000000000)
                __testlib_fail("random_t::distinct here expected to - from + 1 <= 1000000000");
            vector<T> _p(perm(int(_n), _from));
            _result.insert(_result.end(), _p.begin(), _p.begin() + _size);
        }

        return _result;
    }

    /* Returns `size` unordered (unsorted) distinct numbers between `0` and `upper`-1. */
    template<typename T>
    vector<T> distinct(int _size, T _upper) {
        if (_size < 0)
            __testlib_fail("random_t::distinct expected size >= 0");
        if (_size == 0)
            return vector<T>();

        if (_upper <= 0)
            __testlib_fail("random_t::distinct expected upper > 0");
        if (_size > _upper)
            __testlib_fail("random_t::distinct expected size <= upper");

        return distinct(_size, T(0), _upper - 1);
    }

    /* Returns random (unsorted) partition which is a representation of sum as a sum of integers not less than min_part. */
    template<typename T>
    vector<T> partition(int _size, T _sum, T _min_part) {
        if (_size < 0)
            __testlib_fail("random_t::partition: size < 0");
        if (_size == 0 && _sum != 0)
            __testlib_fail("random_t::partition: size == 0 && sum != 0");
        if (_min_part * _size > _sum)
            __testlib_fail("random_t::partition: min_part * size > sum");
        if (_size == 0 && _sum == 0)
            return vector<T>();

        T _total = _sum;
        _sum -= _min_part * _size;

        vector<T> _septums(_size);
        vector<T> _d = distinct(_size - 1, T(1), T(_sum + _size - 1));
        for (int _i = 0; _i + 1 < _size; _i++)
            _septums[_i + 1] = _d[_i];
        sort(_septums.begin(), _septums.end());

        vector<T> _result(_size);
        for (int _i = 0; _i + 1 < _size; _i++)
            _result[_i] = _septums[_i + 1] - _septums[_i] - 1;
        _result[_size - 1] = _sum + _size - 1 - _septums.back();

        for (size_t _i = 0; _i < _result.size(); _i++)
            _result[_i] += _min_part;

        T _result_sum = 0;
        for (size_t _i = 0; _i < _result.size(); _i++)
            _result_sum += _result[_i];
        if (_result_sum != _total)
            __testlib_fail("random_t::partition: partition sum is expected to be the given sum");

        if (*min_element(_result.begin(), _result.end()) < _min_part)
            __testlib_fail("random_t::partition: partition min is expected to be no less than the given min_part");

        if (int(_result.size()) != _size || _result.size() != (size_t) _size)
            __testlib_fail("random_t::partition: partition size is expected to be equal to the given size");

        return _result;
    }

    /* Returns random (unsorted) partition which is a representation of sum as a sum of positive integers. */
    template<typename T>
    vector<T> partition(int _size, T _sum) {
        return partition(_size, _sum, T(1));
    }
};

const int random_t::lim = 25;
const unsigned long long random_t::multiplier = 0x5DEECE66DLL;
const unsigned long long random_t::addend = 0xBLL;
const unsigned long long random_t::mask = (1LL << 48) - 1;
int random_t::version = -1;

/* Pattern implementation */
bool pattern::matches(const string &str) const {
    return matches(str, 0);
}

static bool __pattern_isSlash(const string &s, size_t pos) {
    return s[pos] == '\\';
}

#ifdef __GNUC__
__attribute__((pure))
#endif
static bool __pattern_isCommandChar(const string &s, size_t pos, char value) {
    if (pos >= s.length())
        return false;

    int slashes = 0;

    int before = int(pos) - 1;
    while (before >= 0 && s[before] == '\\')
        before--, slashes++;

    return slashes % 2 == 0 && s[pos] == value;
}

static char __pattern_getChar(const string &s, size_t &pos) {
    if (__pattern_isSlash(s, pos))
        pos += 2;
    else
        pos++;

    return s[pos - 1];
}

#ifdef __GNUC__
__attribute__((pure))
#endif
static int __pattern_greedyMatch(const string &s, size_t pos, const vector<char> chars) {
    int result = 0;

    while (pos < s.length()) {
        char c = s[pos++];
        if (!binary_search(chars.begin(), chars.end(), c))
            break;
        else
            result++;
    }

    return result;
}

string pattern::src() const {
    return s;
}

bool pattern::matches(const string &str, size_t pos) const {
    string result;

    if (to > 0) {
        int size = __pattern_greedyMatch(str, pos, chars);
        if (size < from)
            return false;
        if (size > to)
            size = to;
        pos += size;
    }

    if (children.size() > 0) {
        for (size_t child = 0; child < children.size(); child++)
            if (children[child].matches(str, pos))
                return true;
        return false;
    } else
        return pos == str.length();
}

string pattern::next(random_t &rnd) const {
    string result;
    result.reserve(20);

    if (to == INT_MAX)
        __testlib_fail("pattern::next(random_t& rnd): can't process character '*' for generation");

    if (to > 0) {
        int count = rnd.next(to - from + 1) + from;
        for (int i = 0; i < count; i++)
            result += chars[rnd.next(int(chars.size()))];
    }

    if (children.size() > 0) {
        int child = rnd.next(int(children.size()));
        result += children[child].next(rnd);
    }

    return result;
}

static void __pattern_scanCounts(const string &s, size_t &pos, int &from, int &to) {
    if (pos >= s.length()) {
        from = to = 1;
        return;
    }

    if (__pattern_isCommandChar(s, pos, '{')) {
        vector<string> parts;
        string part;

        pos++;

        while (pos < s.length() && !__pattern_isCommandChar(s, pos, '}')) {
            if (__pattern_isCommandChar(s, pos, ','))
                parts.push_back(part), part = "", pos++;
            else
                part += __pattern_getChar(s, pos);
        }

        if (part != "")
            parts.push_back(part);

        if (!__pattern_isCommandChar(s, pos, '}'))
            __testlib_fail("pattern: Illegal pattern (or part) \"" + s + "\"");

        pos++;

        if (parts.size() < 1 || parts.size() > 2)
            __testlib_fail("pattern: Illegal pattern (or part) \"" + s + "\"");

        vector<int> numbers;

        for (size_t i = 0; i < parts.size(); i++) {
            if (parts[i].length() == 0)
                __testlib_fail("pattern: Illegal pattern (or part) \"" + s + "\"");
            int number;
#ifdef _MSC_VER
            if (sscanf_s(parts[i].c_str(), "%d", &number) != 1)
#else
            if (sscanf(parts[i].c_str(), "%d", &number) != 1)
#endif
                __testlib_fail("pattern: Illegal pattern (or part) \"" + s + "\"");
            numbers.push_back(number);
        }

        if (numbers.size() == 1)
            from = to = numbers[0];
        else
            from = numbers[0], to = numbers[1];

        if (from > to)
            __testlib_fail("pattern: Illegal pattern (or part) \"" + s + "\"");
    } else {
        if (__pattern_isCommandChar(s, pos, '?')) {
            from = 0, to = 1, pos++;
            return;
        }

        if (__pattern_isCommandChar(s, pos, '*')) {
            from = 0, to = INT_MAX, pos++;
            return;
        }

        if (__pattern_isCommandChar(s, pos, '+')) {
            from = 1, to = INT_MAX, pos++;
            return;
        }

        from = to = 1;
    }
}

static vector<char> __pattern_scanCharSet(const string &s, size_t &pos) {
    if (pos >= s.length())
        __testlib_fail("pattern: Illegal pattern (or part) \"" + s + "\"");

    vector<char> result;

    if (__pattern_isCommandChar(s, pos, '[')) {
        pos++;
        bool negative = __pattern_isCommandChar(s, pos, '^');
        if (negative)
            pos++;

        char prev = 0;

        while (pos < s.length() && !__pattern_isCommandChar(s, pos, ']')) {
            if (__pattern_isCommandChar(s, pos, '-') && prev != 0) {
                pos++;

                if (pos + 1 == s.length() || __pattern_isCommandChar(s, pos, ']')) {
                    result.push_back(prev);
                    prev = '-';
                    continue;
                }

                char next = __pattern_getChar(s, pos);
                if (prev > next)
                    __testlib_fail("pattern: Illegal pattern (or part) \"" + s + "\"");

                for (char c = prev; c != next; c++)
                    result.push_back(c);
                result.push_back(next);

                prev = 0;
            } else {
                if (prev != 0)
                    result.push_back(prev);
                prev = __pattern_getChar(s, pos);
            }
        }

        if (prev != 0)
            result.push_back(prev);

        if (!__pattern_isCommandChar(s, pos, ']'))
            __testlib_fail("pattern: Illegal pattern (or part) \"" + s + "\"");

        pos++;

        if (negative) {
            sort(result.begin(), result.end());
            vector<char> actuals;
            for (int code = 0; code < 255; code++) {
                char c = char(code);
                if (!binary_search(result.begin(), result.end(), c))
                    actuals.push_back(c);
            }
            result = actuals;
        }

        sort(result.begin(), result.end());
    } else
        result.push_back(__pattern_getChar(s, pos));

    return result;
}

pattern::pattern(string ptrn) : s(ptrn), from(0), to(0) {
    string t;
    for (size_t i = 0; i < ptrn.length(); i++)
        if (!__pattern_isCommandChar(ptrn, i, ' '))
            t += ptrn[i];
    ptrn = t;

    int opened = 0;
    int firstClose = -1;
    vector<int> seps;

    for (size_t i = 0; i < ptrn.length(); i++) {
        if (__pattern_isCommandChar(ptrn, i, '(')) {
            opened++;
            continue;
        }

        if (__pattern_isCommandChar(ptrn, i, ')')) {
            opened--;
            if (opened == 0 && firstClose == -1)
                firstClose = int(i);
            continue;
        }

        if (opened < 0)
            __testlib_fail("pattern: Illegal pattern (or part) \"" + ptrn + "\"");

        if (__pattern_isCommandChar(ptrn, i, '|') && opened == 0)
            seps.push_back(int(i));
    }

    if (opened != 0)
        __testlib_fail("pattern: Illegal pattern (or part) \"" + ptrn + "\"");

    if (seps.size() == 0 && firstClose + 1 == (int) ptrn.length()
        && __pattern_isCommandChar(ptrn, 0, '(') && __pattern_isCommandChar(ptrn, ptrn.length() - 1, ')')) {
        children.push_back(pattern(ptrn.substr(1, ptrn.length() - 2)));
    } else {
        if (seps.size() > 0) {
            seps.push_back(int(ptrn.length()));
            int last = 0;

            for (size_t i = 0; i < seps.size(); i++) {
                children.push_back(pattern(ptrn.substr(last, seps[i] - last)));
                last = seps[i] + 1;
            }
        } else {
            size_t pos = 0;
            chars = __pattern_scanCharSet(ptrn, pos);
            __pattern_scanCounts(ptrn, pos, from, to);
            if (pos < ptrn.length())
                children.push_back(pattern(ptrn.substr(pos)));
        }
    }
}

/* End of pattern implementation */

random_t rnd;

/*
 * Do not use random_shuffle, because it will produce different result
 * for different C++ compilers.
 *
 * This implementation uses testlib random_t to produce random numbers, so
 * it is stable.
 */
template<typename _RandomAccessIter>
void shuffle(_RandomAccessIter __first, _RandomAccessIter __last) {
    if (__first == __last) return;
    for (_RandomAccessIter __i = __first + 1; __i != __last; ++__i)
        iter_swap(__i, __first + rnd.next(int(__i - __first) + 1));
}

template<typename C>
inline bool isEoln(C _c) {
    return (_c == LF || _c == CR);
}

template<typename C>
inline bool isBlanks(C _c) {
    return (_c == LF || _c == CR || _c == SPACE || _c == TAB);
}

inline string trim(const string &s) {
    if (s.empty())
        return s;

    int left = 0;
    while (left < int(s.length()) && isBlanks(s[left]))
        left++;
    if (left >= int(s.length()))
        return "";

    int right = int(s.length()) - 1;
    while (right >= 0 && isBlanks(s[right]))
        right--;
    if (right < 0)
        return "";

    return s.substr(left, right - left + 1);
}

static string __testlib_part(const string &s) {
    string t;
    for (size_t i = 0; i < s.length(); i++)
        if (s[i] != '\0')
            t += s[i];
        else
            t += '~';
    if (t.length() <= 64)
        return t;
    else
        return t.substr(0, 30) + "..." + t.substr(s.length() - 31, 31);
}

class FileInputStreamReader {
private:
    FILE *file;
    string name;
    int line;
    vector<int> undoChars;

    inline int postprocessGetc(int getcResult) {
        if (getcResult != EOF)
            return getcResult;
        else
            return EOFC;
    }

    int getc(FILE *f) {
        int c;

        if (undoChars.empty()) {
            c = ::getc(f);
        } else {
            c = undoChars.back();
            undoChars.pop_back();
        }

        if (c == LF)
            line++;
        return c;
    }

    int ungetc(int c) {
        if (c == LF)
            line--;
        undoChars.push_back(c);
        return c;
    }

public:
    FileInputStreamReader(FILE *f, const string &fileName)
            : file(f), name(fileName), line(1) {
    }

    int curChar() {
        if (feof(file))
            return EOFC;
        else {
            int c = getc(file);
            ungetc(c);
            return postprocessGetc(c);
        }
    }

    int nextChar() {
        if (feof(file))
            return EOFC;
        else
            return postprocessGetc(getc(file));
    }

    void skipChar() {
        getc(file);
    }

    void unreadChar(int c) {
        ungetc(c);
    }

    int getLine() {
        return line;
    }

    bool eof() {
        if (NULL == file || feof(file))
            return true;
        else {
            int c = nextChar();
            if (c == EOFC || (c == EOF && feof(file)))
                return true;
            unreadChar(c);
            return false;
        }
    }

    void close() {
        if (NULL != file) {
            fclose(file);
            file = NULL;
        }
    }
};

/*
 * The stream to read the test in validators.
 * Each read*() method moves pointer to the next character after the read value.
 */
struct InStream {
    InStream()
            : reader(NULL), lastLine(-1), name(""), mode(_input), strict(false), readManyIteration(NO_INDEX),
              maxTokenLength(32 * 1024 * 1024), maxMessageLength(32000) {
    }

    ~InStream() {
        close();
    }

    FileInputStreamReader *reader;
    int lastLine;

    string name;
    TMode mode;
    bool strict;

    string _tmpReadToken;
    /* The index of the value in messages, inside the functions that read many values. */
    int readManyIteration;
    const static int NO_INDEX = INT_MAX;
    size_t maxTokenLength;
    size_t maxMessageLength;

    void init(FILE *f, const string &fileName, TMode type) {
        close();
        name = fileName;
        mode = type;
        __testlib_set_binary(f);
        reader = new FileInputStreamReader(f, name);
    }

    /* Moves stream pointer to the first non-white-space character or EOF. */
    void skipBlanks() {
        while (isBlanks(reader->curChar()))
            reader->skipChar();
    }

    /* Returns current character in the stream. Doesn't remove it from stream. */
    char curChar() {
        return char(reader->curChar());
    }

    /* Moves stream pointer one character forward. */
    void skipChar() {
        reader->skipChar();
    }

    /* Returns current character and moves pointer one character forward. */
    char nextChar() {
        return char(reader->nextChar());
    }

    /* Returns current character and moves pointer one character forward. */
    char readChar() {
        return nextChar();
    }

    /* As "readChar()" but ensures that the result is equal to given parameter. */
    char readChar(char c) {
        lastLine = reader->getLine();
        char found = readChar();
        if (c != found) {
            if (!isEoln(found))
                quit(_pe, ("Unexpected character '" + string(1, found) + "', but '" + string(1, c) +
                           "' expected").c_str());
            else
                quit(_pe, ("Unexpected character " + ("#" + to_string(int(found))) + ", but '" + string(1, c) +
                           "' expected").c_str());
        }
        return found;
    }

    /* As "readChar()" but ensures that the result is equal to the space (code=32). */
    char readSpace() {
        return readChar(' ');
    }

    /* Puts back the data byte into the stream (cannot put back EOF). */
    void unreadChar(char c) {
        reader->unreadChar((unsigned char) c);
    }

    /* Checks that current position is EOF. If not it doesn't move stream pointer. */
    bool eof() {
        if (!strict && NULL == reader)
            return true;

        return reader->eof();
    }

    /* Moves pointer to the first non-white-space character and calls "eof()". */
    bool seekEof() {
        if (!strict && NULL == reader)
            return true;
        skipBlanks();
        return eof();
    }

    /* Checks that current position contains EOLN ("\n"). If not it doesn't move stream pointer. */
    bool eoln() {
        if (!strict && NULL == reader)
            return true;

        int c = reader->nextChar();

        if (!strict) {
            if (c == EOFC)
                return true;

            if (c == CR) {
                c = reader->nextChar();

                if (c != LF) {
                    reader->unreadChar(c);
                    reader->unreadChar(CR);
                    return false;
                } else
                    return true;
            }

            if (c == LF)
                return true;

            reader->unreadChar(c);
            return false;
        } else {
            if (c != LF) {
                reader->unreadChar(c);
                return false;
            }

            return true;
        }
    }

    /* Skips spaces and tabs and calls "eoln()". */
    bool seekEoln() {
        if (!strict && NULL == reader)
            return true;

        int cur;
        do {
            cur = reader->nextChar();
        } while (cur == SPACE || cur == TAB);

        reader->unreadChar(cur);
        return eoln();
    }

    /* Moves the pointer to the beginning of the next line. */
    void nextLine() {
        readLine();
    }

    /* Reads new token. Ignores white-spaces into the non-strict mode (validators are strict). */
    void readWordTo(string &result) {
        if (!strict)
            skipBlanks();

        lastLine = reader->getLine();
        int cur = reader->nextChar();

        if (cur == EOFC)
            quit(_unexpected_eof, "Unexpected end of file - token expected");

        if (isBlanks(cur))
            quit(_pe, "Unexpected white-space - token expected");

        result.clear();

        while (!(isBlanks(cur) || cur == EOFC)) {
            result += char(cur);

            // You can change maxTokenLength.
            // Example: 'inf.maxTokenLength = 128 * 1024 * 1024;'.
            if (result.length() > maxTokenLength)
                quitf(_pe, "Length of token exceeds %d, token is '%s...'", int(maxTokenLength),
                      __testlib_part(result).c_str());

            cur = reader->nextChar();
        }

        reader->unreadChar(cur);

        if (result.length() == 0)
            quit(_unexpected_eof, "Unexpected end of file or white-space - token expected");
    }

    /* Reads size values with readOne, separated by single spaces when space is true (validators are strict);
       the values are numbered from indexBase in the messages (the original does this with a macro). */
    template<typename T, typename F>
    vector<T> readMany(const char *functionName, int size, int indexBase, bool space, F readOne) {
        if (size < 0)
            quit(_fail, (string(functionName) + ": size should be non-negative.").c_str());
        if (size > 100000000)
            quit(_fail, (string(functionName) + ": size should be at most 100000000.").c_str());

        vector<T> result(size);
        readManyIteration = indexBase;

        for (int i = 0; i < size; i++) {
            result[i] = readOne();
            readManyIteration++;
            if (strict && space && i + 1 < size)
                readSpace();
        }

        readManyIteration = NO_INDEX;
        return result;
    }

    /* As "readWordTo()" but ensures that the token matches the pattern. */
    void readWordTo(string &result, const pattern &p, const string &variableName = "") {
        readWordTo(result);
        if (!p.matches(result)) {
            if (readManyIteration == NO_INDEX) {
                if (variableName.empty())
                    quit(_wa, ("Token \"" + __testlib_part(result) + "\" doesn't correspond to pattern \"" + p.src() +
                               "\"").c_str());
                else
                    quit(_wa, ("Token parameter [name=" + variableName + "] equals to \"" + __testlib_part(result) +
                               "\", doesn't correspond to pattern \"" + p.src() + "\"").c_str());
            } else {
                if (variableName.empty())
                    quit(_wa, ("Token element [index=" + to_string(readManyIteration) + "] equals to \"" +
                               __testlib_part(result) + "\" doesn't correspond to pattern \"" + p.src() + "\"").c_str());
                else
                    quit(_wa, ("Token element " + variableName + "[" + to_string(readManyIteration) + "] equals to \"" +
                               __testlib_part(result) + "\", doesn't correspond to pattern \"" + p.src() + "\"").c_str());
            }
        }
    }

    void readWordTo(string &result, const string &ptrn, const string &variableName = "") {
        readWordTo(result, pattern(ptrn), variableName);
    }

    /* A token is the same as a word. */
    void readTokenTo(string &result) {
        readWordTo(result);
    }

    void readTokenTo(string &result, const pattern &p, const string &variableName = "") {
        readWordTo(result, p, variableName);
    }

    void readTokenTo(string &result, const string &ptrn, const string &variableName = "") {
        readWordTo(result, ptrn, variableName);
    }

    /* Reads new token (the characters up to a white-space or EOF). */
    string readWord() {
        readWordTo(_tmpReadToken);
        return _tmpReadToken;
    }

    string readWord(const pattern &p, const string &variableName = "") {
        readWordTo(_tmpReadToken, p, variableName);
        return _tmpReadToken;
    }

    string readWord(const string &ptrn, const string &variableName = "") {
        return readWord(pattern(ptrn), variableName);
    }

    string readToken() {
        return readWord();
    }

    string readToken(const pattern &p, const string &variableName = "") {
        return readWord(p, variableName);
    }

    string readToken(const string &ptrn, const string &variableName = "") {
        return readWord(ptrn, variableName);
    }

    /* Reads size tokens separated by single spaces. */
    vector<string> readWords(int size, int indexBase = 1) {
        return readMany<string>("readWords", size, indexBase, true, [&] { return readWord(); });
    }

    vector<string> readWords(int size, const pattern &p, const string &variablesName = "", int indexBase = 1) {
        return readMany<string>("readWords", size, indexBase, true, [&] { return readWord(p, variablesName); });
    }

    vector<string> readWords(int size, const string &ptrn, const string &variablesName = "", int indexBase = 1) {
        return readWords(size, pattern(ptrn), variablesName, indexBase);
    }

    vector<string> readTokens(int size, int indexBase = 1) {
        return readMany<string>("readTokens", size, indexBase, true, [&] { return readToken(); });
    }

    vector<string> readTokens(int size, const pattern &p, const string &variablesName = "", int indexBase = 1) {
        return readMany<string>("readTokens", size, indexBase, true, [&] { return readToken(p, variablesName); });
    }

    vector<string> readTokens(int size, const string &ptrn, const string &variablesName = "", int indexBase = 1) {
        return readTokens(size, pattern(ptrn), variablesName, indexBase);
    }

    long long stringToLongLong(const char *buffer) {
        size_t length = strlen(buffer);
        if (length == 0 || length > 20)
            quit(_pe, ("Expected integer, but \"" + __testlib_part(buffer) + "\" found").c_str());

        bool has_minus = (length > 1 && buffer[0] == '-');
        int zeroes = 0;
        bool processingZeroes = true;

        for (int i = (has_minus ? 1 : 0); i < int(length); i++) {
            if (buffer[i] == '0' && processingZeroes)
                zeroes++;
            else
                processingZeroes = false;

            if (buffer[i] < '0' || buffer[i] > '9')
                quit(_pe, ("Expected integer, but \"" + __testlib_part(buffer) + "\" found").c_str());
        }

        long long int result = 0;
        try {
            result = stoll(buffer);
        } catch (const exception&) {
            quit(_pe, ("Expected integer, but \"" + __testlib_part(buffer) + "\" found").c_str());
        } catch (...) {
            quit(_pe, ("Expected integer, but \"" + __testlib_part(buffer) + "\" found").c_str());
        }

        if ((zeroes > 0 && (result != 0 || has_minus)) || zeroes > 1)
            quit(_pe, ("Expected integer, but \"" + __testlib_part(buffer) + "\" found").c_str());

        return result;
    }

    long long stringToLongLong(const string &buffer) {
        for (size_t i = 0; i < buffer.length(); i++)
            if (buffer[i] == '\0')
                quit(_pe, ("Expected integer, but \"" + __testlib_part(buffer) + "\" found (it contains \\0)").c_str());
        return stringToLongLong(buffer.c_str());
    }

    unsigned long long stringToUnsignedLongLong(const char *buffer) {
        size_t length = strlen(buffer);

        if (length == 0 || length > 20)
            quit(_pe, ("Expected unsigned integer, but \"" + __testlib_part(buffer) + "\" found").c_str());
        if (length > 1 && buffer[0] == '0')
            quit(_pe, ("Expected unsigned integer, but \"" + __testlib_part(buffer) + "\" found").c_str());

        for (int i = 0; i < int(length); i++) {
            if (buffer[i] < '0' || buffer[i] > '9')
                quit(_pe, ("Expected unsigned integer, but \"" + __testlib_part(buffer) + "\" found").c_str());
        }

        unsigned long long result = 0;
        try {
            result = stoull(buffer);
        } catch (const exception&) {
            quit(_pe, ("Expected unsigned integer, but \"" + __testlib_part(buffer) + "\" found").c_str());
        } catch (...) {
            quit(_pe, ("Expected unsigned integer, but \"" + __testlib_part(buffer) + "\" found").c_str());
        }

        return result;
    }

    unsigned long long stringToUnsignedLongLong(const string &buffer) {
        for (size_t i = 0; i < buffer.length(); i++)
            if (buffer[i] == '\0')
                quit(_pe, ("Expected unsigned integer, but \"" + __testlib_part(buffer) + "\" found (it contains \\0)").c_str());
        return stringToUnsignedLongLong(buffer.c_str());
    }

    double stringToDouble(const char *buffer) {
        double result = 0;

        size_t length = strlen(buffer);

        int minusCount = 0;
        int plusCount = 0;
        int decimalPointCount = 0;
        int digitCount = 0;
        int eCount = 0;

        for (size_t i = 0; i < length; i++) {
            if (('0' <= buffer[i] && buffer[i] <= '9') || buffer[i] == '.'
                || buffer[i] == 'e' || buffer[i] == 'E'
                || buffer[i] == '-' || buffer[i] == '+') {
                if ('0' <= buffer[i] && buffer[i] <= '9')
                    digitCount++;
                if (buffer[i] == 'e' || buffer[i] == 'E')
                    eCount++;
                if (buffer[i] == '-')
                    minusCount++;
                if (buffer[i] == '+')
                    plusCount++;
                if (buffer[i] == '.')
                    decimalPointCount++;
            } else
                quit(_pe, ("Expected double, but \"" + __testlib_part(buffer) + "\" found").c_str());
        }

        // If for sure is not a number in standard notation or in e-notation.
        if (digitCount == 0 || minusCount > 2 || plusCount > 2 || decimalPointCount > 1 || eCount > 1)
            quit(_pe, ("Expected double, but \"" + __testlib_part(buffer) + "\" found").c_str());

        string suffix(length + 1, '\0');
        int scanned = sscanf(buffer, "%lf%s", &result, &suffix[0]);
        bool empty = suffix[0] == '\0';

        if (scanned == 1 || (scanned == 2 && empty)) {
            if (__testlib_isNaN(result))
                quit(_pe, ("Expected double, but \"" + __testlib_part(buffer) + "\" found").c_str());
            return result;
        } else
            quit(_pe, ("Expected double, but \"" + __testlib_part(buffer) + "\" found").c_str());
    }

    double stringToDouble(const string &buffer) {
        for (size_t i = 0; i < buffer.length(); i++)
            if (buffer[i] == '\0')
                quit(_pe, ("Expected double, but \"" + __testlib_part(buffer) + "\" found (it contains \\0)").c_str());
        return stringToDouble(buffer.c_str());
    }

    /* A double without exponent, with an optional minus, no leading zeros and the given count of digits after the point. */
    double stringToStrictDouble(const char *buffer, int minAfterPointDigitCount, int maxAfterPointDigitCount) {
        if (minAfterPointDigitCount < 0)
            quit(_fail, "stringToStrictDouble: minAfterPointDigitCount should be non-negative.");

        if (minAfterPointDigitCount > maxAfterPointDigitCount)
            quit(_fail, "stringToStrictDouble: minAfterPointDigitCount should be less or equal to maxAfterPointDigitCount.");

        double result = 0;

        size_t length = strlen(buffer);

        if (length == 0 || length > 1000)
            quit(_pe, ("Expected strict double, but \"" + __testlib_part(buffer) + "\" found").c_str());

        if (buffer[0] != '-' && (buffer[0] < '0' || buffer[0] > '9'))
            quit(_pe, ("Expected strict double, but \"" + __testlib_part(buffer) + "\" found").c_str());

        int pointPos = -1;
        for (size_t i = 1; i + 1 < length; i++) {
            if (buffer[i] == '.') {
                if (pointPos > -1)
                    quit(_pe, ("Expected strict double, but \"" + __testlib_part(buffer) + "\" found").c_str());
                pointPos = int(i);
            }
            if (buffer[i] != '.' && (buffer[i] < '0' || buffer[i] > '9'))
                quit(_pe, ("Expected strict double, but \"" + __testlib_part(buffer) + "\" found").c_str());
        }

        if (buffer[length - 1] < '0' || buffer[length - 1] > '9')
            quit(_pe, ("Expected strict double, but \"" + __testlib_part(buffer) + "\" found").c_str());

        int afterDigitsCount = (pointPos == -1 ? 0 : int(length) - pointPos - 1);
        if (afterDigitsCount < minAfterPointDigitCount || afterDigitsCount > maxAfterPointDigitCount)
            quit(_pe, ("Expected strict double with number of digits after point in range ["
                       + to_string(minAfterPointDigitCount)
                       + ","
                       + to_string(maxAfterPointDigitCount)
                       + "], but \"" + __testlib_part(buffer) + "\" found").c_str());

        int firstDigitPos = -1;
        for (size_t i = 0; i < length; i++)
            if (buffer[i] >= '0' && buffer[i] <= '9') {
                firstDigitPos = int(i);
                break;
            }

        if (firstDigitPos > 1 || firstDigitPos == -1)
            quit(_pe, ("Expected strict double, but \"" + __testlib_part(buffer) + "\" found").c_str());

        if (buffer[firstDigitPos] == '0' && firstDigitPos + 1 < int(length)
            && buffer[firstDigitPos + 1] >= '0' && buffer[firstDigitPos + 1] <= '9')
            quit(_pe, ("Expected strict double, but \"" + __testlib_part(buffer) + "\" found").c_str());

        string suffix(length + 1, '\0');
        int scanned = sscanf(buffer, "%lf%s", &result, &suffix[0]);
        bool empty = suffix[0] == '\0';

        if (scanned == 1 || (scanned == 2 && empty)) {
            if (__testlib_isNaN(result) || __testlib_isInfinite(result))
                quit(_pe, ("Expected double, but \"" + __testlib_part(buffer) + "\" found").c_str());
            if (buffer[0] == '-' && result >= 0)
                quit(_pe, ("Redundant minus in \"" + __testlib_part(buffer) + "\" found").c_str());
            return result;
        } else
            quit(_pe, ("Expected double, but \"" + __testlib_part(buffer) + "\" found").c_str());
    }

    double stringToStrictDouble(const string &buffer, int minAfterPointDigitCount, int maxAfterPointDigitCount) {
        for (size_t i = 0; i < buffer.length(); i++)
            if (buffer[i] == '\0')
                quit(_pe, ("Expected double, but \"" + __testlib_part(buffer) + "\" found (it contains \\0)").c_str());
        return stringToStrictDouble(buffer.c_str(), minAfterPointDigitCount, maxAfterPointDigitCount);
    }

    /* Fails for a value out of its range; inside the functions that read many values, the message has its index. */
    TESTLIB_NORETURN void quitRange(const string &kind, const string &value, const string &range,
                                    const string &variableName) {
        string message;
        if (readManyIteration == NO_INDEX) {
            if (variableName.empty())
                message = kind + " " + value + " violates the range " + range;
            else
                message = kind + " parameter [name=" + variableName + "] equals to " + value + ", violates the range " + range;
        } else {
            if (variableName.empty())
                message = kind + " element [index=" + to_string(readManyIteration) + "] equals to " + value +
                          ", violates the range " + range;
            else
                message = kind + " element " + variableName + "[" + to_string(readManyIteration) + "] equals to " + value +
                          ", violates the range " + range;
        }
        quit(_wa, message.c_str());
    }

    /* Reads new int. Ignores white-spaces into the non-strict mode (validators are strict). */
    int readInteger() {
        if (!strict && seekEof())
            quit(_unexpected_eof, "Unexpected end of file - int32 expected");

        readWordTo(_tmpReadToken);

        long long value = stringToLongLong(_tmpReadToken);
        if (value < INT_MIN || value > INT_MAX)
            quit(_pe, ("Expected int32, but \"" + __testlib_part(_tmpReadToken) + "\" found").c_str());

        return int(value);
    }

    int readInt() {
        return readInteger();
    }

    /* Reads new long long. */
    long long readLong() {
        if (!strict && seekEof())
            quit(_unexpected_eof, "Unexpected end of file - int64 expected");

        readWordTo(_tmpReadToken);

        return stringToLongLong(_tmpReadToken);
    }

    /* Reads new unsigned long long. */
    unsigned long long readUnsignedLong() {
        if (!strict && seekEof())
            quit(_unexpected_eof, "Unexpected end of file - int64 expected");

        readWordTo(_tmpReadToken);

        return stringToUnsignedLongLong(_tmpReadToken);
    }

    /* As "readInt()" but ensures that the value is in the range [minv, maxv]. */
    int readInt(int minv, int maxv, const string &variableName = "") {
        int result = readInt();
        if (result < minv || result > maxv)
            quitRange("Integer", to_string(result),
                      "[" + toHumanReadableString(minv) + ", " + toHumanReadableString(maxv) + "]", variableName);
        return result;
    }

    int readInteger(int minv, int maxv, const string &variableName = "") {
        return readInt(minv, maxv, variableName);
    }

    long long readLong(long long minv, long long maxv, const string &variableName = "") {
        long long result = readLong();
        if (result < minv || result > maxv)
            quitRange("Integer", to_string(result),
                      "[" + toHumanReadableString(minv) + ", " + toHumanReadableString(maxv) + "]", variableName);
        return result;
    }

    unsigned long long readUnsignedLong(unsigned long long minv, unsigned long long maxv, const string &variableName = "") {
        unsigned long long result = readUnsignedLong();
        if (result < minv || result > maxv)
            quitRange("Unsigned integer", to_string(result),
                      "[" + toHumanReadableString(minv) + ", " + toHumanReadableString(maxv) + "]", variableName);
        return result;
    }

    unsigned long long readLong(unsigned long long minv, unsigned long long maxv, const string &variableName = "") {
        return readUnsignedLong(minv, maxv, variableName);
    }

    /* Reads size integers separated by single spaces. */
    vector<int> readInts(int size, int minv, int maxv, const string &variablesName = "", int indexBase = 1) {
        return readMany<int>("readInts", size, indexBase, true, [&] { return readInt(minv, maxv, variablesName); });
    }

    vector<int> readInts(int size, int indexBase = 1) {
        return readMany<int>("readInts", size, indexBase, true, [&] { return readInt(); });
    }

    vector<int> readIntegers(int size, int minv, int maxv, const string &variablesName = "", int indexBase = 1) {
        return readMany<int>("readIntegers", size, indexBase, true, [&] { return readInt(minv, maxv, variablesName); });
    }

    vector<int> readIntegers(int size, int indexBase = 1) {
        return readMany<int>("readIntegers", size, indexBase, true, [&] { return readInt(); });
    }

    vector<long long> readLongs(int size, long long minv, long long maxv, const string &variablesName = "", int indexBase = 1) {
        return readMany<long long>("readLongs", size, indexBase, true, [&] { return readLong(minv, maxv, variablesName); });
    }

    vector<long long> readLongs(int size, int indexBase = 1) {
        return readMany<long long>("readLongs", size, indexBase, true, [&] { return readLong(); });
    }

    /* Only declared in the original. */
    vector<unsigned long long> readLongs(int size, unsigned long long minv, unsigned long long maxv,
                                         const string &variablesName = "", int indexBase = 1) {
        return readMany<unsigned long long>("readLongs", size, indexBase, true,
                                            [&] { return readLong(minv, maxv, variablesName); });
    }

    vector<unsigned long long> readUnsignedLongs(int size, unsigned long long minv, unsigned long long maxv,
                                                 const string &variablesName = "", int indexBase = 1) {
        return readMany<unsigned long long>("readUnsignedLongs", size, indexBase, true,
                                            [&] { return readUnsignedLong(minv, maxv, variablesName); });
    }

    vector<unsigned long long> readUnsignedLongs(int size, int indexBase = 1) {
        return readMany<unsigned long long>("readUnsignedLongs", size, indexBase, true, [&] { return readUnsignedLong(); });
    }

    /* Reads new double (exponents like 1e-5 are allowed). */
    double readReal() {
        if (!strict && seekEof())
            quit(_unexpected_eof, "Unexpected end of file - double expected");

        return stringToDouble(readWord());
    }

    double readDouble() {
        return readReal();
    }

    double readReal(double minv, double maxv, const string &variableName = "") {
        double result = readReal();
        if (result < minv || result > maxv)
            quitRange("Double", vtos(result), "[" + vtos(minv) + ", " + vtos(maxv) + "]", variableName);
        return result;
    }

    double readDouble(double minv, double maxv, const string &variableName = "") {
        return readReal(minv, maxv, variableName);
    }

    vector<double> readReals(int size, double minv, double maxv, const string &variablesName = "", int indexBase = 1) {
        return readMany<double>("readReals", size, indexBase, true, [&] { return readReal(minv, maxv, variablesName); });
    }

    vector<double> readReals(int size, int indexBase = 1) {
        return readMany<double>("readReals", size, indexBase, true, [&] { return readReal(); });
    }

    vector<double> readDoubles(int size, double minv, double maxv, const string &variablesName = "", int indexBase = 1) {
        return readMany<double>("readDoubles", size, indexBase, true, [&] { return readDouble(minv, maxv, variablesName); });
    }

    vector<double> readDoubles(int size, int indexBase = 1) {
        return readMany<double>("readDoubles", size, indexBase, true, [&] { return readDouble(); });
    }

    /* As "readReal()" but in the strict form (see "stringToStrictDouble()"). */
    double readStrictReal(double minv, double maxv, int minAfterPointDigitCount, int maxAfterPointDigitCount,
                          const string &variableName = "") {
        if (!strict && seekEof())
            quit(_unexpected_eof, "Unexpected end of file - strict double expected");

        double result = stringToStrictDouble(readWord(), minAfterPointDigitCount, maxAfterPointDigitCount);
        if (result < minv || result > maxv)
            quitRange("Strict double", vtos(result), "[" + vtos(minv) + ", " + vtos(maxv) + "]", variableName);
        return result;
    }

    double readStrictDouble(double minv, double maxv, int minAfterPointDigitCount, int maxAfterPointDigitCount,
                            const string &variableName = "") {
        return readStrictReal(minv, maxv, minAfterPointDigitCount, maxAfterPointDigitCount, variableName);
    }

    vector<double> readStrictReals(int size, double minv, double maxv, int minAfterPointDigitCount,
                                   int maxAfterPointDigitCount, const string &variablesName = "", int indexBase = 1) {
        return readMany<double>("readStrictReals", size, indexBase, true, [&] {
            return readStrictReal(minv, maxv, minAfterPointDigitCount, maxAfterPointDigitCount, variablesName);
        });
    }

    vector<double> readStrictDoubles(int size, double minv, double maxv, int minAfterPointDigitCount,
                                     int maxAfterPointDigitCount, const string &variablesName = "", int indexBase = 1) {
        return readMany<double>("readStrictDoubles", size, indexBase, true, [&] {
            return readStrictDouble(minv, maxv, minAfterPointDigitCount, maxAfterPointDigitCount, variablesName);
        });
    }

    /* Reads the rest of the line and the "\n" after it, which isn't added to the result. */
    void readStringTo(string &result) {
        if (NULL == reader)
            quit(_pe, "Expected line");

        result.clear();

        for (;;) {
            int cur = reader->curChar();

            if (cur == LF || cur == EOFC)
                break;

            if (cur == CR) {
                cur = reader->nextChar();
                if (reader->curChar() == LF) {
                    reader->unreadChar(cur);
                    break;
                }
                continue;
            }

            lastLine = reader->getLine();
            result += char(reader->nextChar());
        }

        if (strict)
            readEoln();
        else
            eoln();
    }

    /* As "readStringTo()" but ensures that the line matches the pattern. */
    void readStringTo(string &result, const pattern &p, const string &variableName = "") {
        readStringTo(result);
        if (!p.matches(result)) {
            if (readManyIteration == NO_INDEX) {
                if (variableName.empty())
                    quit(_wa, ("Line \"" + __testlib_part(result) + "\" doesn't correspond to pattern \"" + p.src() +
                               "\"").c_str());
                else
                    quit(_wa, ("Line [name=" + variableName + "] equals to \"" + __testlib_part(result) +
                               "\", doesn't correspond to pattern \"" + p.src() + "\"").c_str());
            } else {
                if (variableName.empty())
                    quit(_wa, ("Line element [index=" + to_string(readManyIteration) + "] equals to \"" +
                               __testlib_part(result) + "\" doesn't correspond to pattern \"" + p.src() + "\"").c_str());
                else
                    quit(_wa, ("Line element " + variableName + "[" + to_string(readManyIteration) + "] equals to \"" +
                               __testlib_part(result) + "\", doesn't correspond to pattern \"" + p.src() + "\"").c_str());
            }
        }
    }

    void readStringTo(string &result, const string &ptrn, const string &variableName = "") {
        readStringTo(result, pattern(ptrn), variableName);
    }

    string readString() {
        readStringTo(_tmpReadToken);
        return _tmpReadToken;
    }

    string readString(const pattern &p, const string &variableName = "") {
        readStringTo(_tmpReadToken, p, variableName);
        return _tmpReadToken;
    }

    string readString(const string &ptrn, const string &variableName = "") {
        readStringTo(_tmpReadToken, ptrn, variableName);
        return _tmpReadToken;
    }

    /* Reads size lines. */
    vector<string> readStrings(int size, int indexBase = 1) {
        return readMany<string>("readStrings", size, indexBase, false, [&] { return readString(); });
    }

    vector<string> readStrings(int size, const pattern &p, const string &variablesName = "", int indexBase = 1) {
        return readMany<string>("readStrings", size, indexBase, false, [&] { return readString(p, variablesName); });
    }

    vector<string> readStrings(int size, const string &ptrn, const string &variablesName = "", int indexBase = 1) {
        return readStrings(size, pattern(ptrn), variablesName, indexBase);
    }

    /* A line is the same as a string. */
    void readLineTo(string &result) {
        readStringTo(result);
    }

    void readLineTo(string &result, const pattern &p, const string &variableName = "") {
        readStringTo(result, p, variableName);
    }

    void readLineTo(string &result, const string &ptrn, const string &variableName = "") {
        readStringTo(result, ptrn, variableName);
    }

    string readLine() {
        return readString();
    }

    string readLine(const pattern &p, const string &variableName = "") {
        return readString(p, variableName);
    }

    string readLine(const string &ptrn, const string &variableName = "") {
        return readString(ptrn, variableName);
    }

    vector<string> readLines(int size, int indexBase = 1) {
        return readMany<string>("readLines", size, indexBase, false, [&] { return readString(); });
    }

    vector<string> readLines(int size, const pattern &p, const string &variablesName = "", int indexBase = 1) {
        return readMany<string>("readLines", size, indexBase, false, [&] { return readString(p, variablesName); });
    }

    vector<string> readLines(int size, const string &ptrn, const string &variablesName = "", int indexBase = 1) {
        return readLines(size, pattern(ptrn), variablesName, indexBase);
    }

    /* Reads "\n" (on every platform). */
    void readEoln() {
        lastLine = reader->getLine();
        if (!eoln())
            quit(_pe, "Expected EOLN");
    }

    /* Ensures that the end of the file is reached. */
    void readEof();

    /* Aborts the program: for the input stream any result becomes FAIL. */
    TESTLIB_NORETURN void quit(TResult result, const char *msg);

    TESTLIB_NORETURN void quitf(TResult result, const char *msg, ...) TESTLIB_PRINTF(3, 4);

    void close() {
        if (NULL != reader) {
            reader->close();
            delete reader;
            reader = NULL;
        }
    }

private:
    InStream(const InStream &);

    InStream &operator=(const InStream &);
};

InStream inf;

struct TestlibFinalizeGuard {
    static bool alive;
    static bool registered;

    int quitCount, readEofCount;

    TestlibFinalizeGuard() : quitCount(0), readEofCount(0) {
    }

    ~TestlibFinalizeGuard();
};

bool TestlibFinalizeGuard::alive = true;
bool TestlibFinalizeGuard::registered = false;
extern TestlibFinalizeGuard testlibFinalizeGuard;

static const int __testlib_LightGray = 0x07;
static const int __testlib_LightRed = 0x0c;
static const int __testlib_LightGreen = 0x0a;

static void __testlib_textColor(int color) {
#ifdef _WIN32
    SetConsoleTextAttribute(GetStdHandle((unsigned long) -11), (unsigned short) color); // STD_OUTPUT_HANDLE
#else
    if (isatty(2)) {
        switch (color) {
            case __testlib_LightRed:
                fprintf(stderr, "\033[1;31m");
                break;
            case __testlib_LightGreen:
                fprintf(stderr, "\033[1;32m");
                break;
            default:
                fprintf(stderr, "\033[0m");
        }
    }
#endif
}

/* Prints the result and the message to stderr and exits with the result's exit code. */
TESTLIB_NORETURN static void __testlib_quit(TResult result, const string &message) {
    if (TestlibFinalizeGuard::alive)
        testlibFinalizeGuard.quitCount++;

    const char *errorName;
    int color = __testlib_LightRed, exitCode;
    switch (result) {
        case _ok:
            errorName = "ok ";
            color = __testlib_LightGreen;
            exitCode = 0;
            break;
        case _wa:
            errorName = "wrong answer ";
            exitCode = 1;
            break;
        case _pe:
        case _unexpected_eof:
            errorName = "wrong output format ";
            exitCode = 2;
            break;
        default:
            errorName = "FAIL ";
            exitCode = 3;
    }

    __testlib_textColor(color);
    fprintf(stderr, "%s", errorName);
    __testlib_textColor(__testlib_LightGray);
    fprintf(stderr, "%s\n", message.c_str());

    inf.close();
    __testlib_textColor(__testlib_LightGray);
    exit(exitCode);
}

TESTLIB_NORETURN void quit(TResult result, const string &msg) {
    __testlib_quit(result, trim(msg));
}

TESTLIB_NORETURN void quit(TResult result, const char *msg) {
    __testlib_quit(result, trim(msg));
}

TESTLIB_PRINTF(2, 3)
TESTLIB_NORETURN void quitf(TResult result, const char *format, ...) {
    va_list ap;
    va_start(ap, format);
    string message = __testlib_vformat(format, ap);
    va_end(ap);
    quit(result, message);
}

TESTLIB_PRINTF(2, 3)
inline void ensuref(bool cond, const char *format, ...) {
    if (!cond) {
        va_list ap;
        va_start(ap, format);
        string message = __testlib_vformat(format, ap);
        va_end(ap);
        quit(_fail, message);
    }
}

TESTLIB_NORETURN void InStream::quit(TResult result, const char *msg) {
    string message = trim(msg);

    // You can change maxMessageLength.
    // Example: 'inf.maxMessageLength = 1024 * 1024;'.
    if (message.length() > maxMessageLength) {
        string warn = "message length exceeds " + to_string(maxMessageLength)
                           + ", the message is truncated: ";
        message = warn + message.substr(0, maxMessageLength - warn.length());
    }

    if (mode != _output && result != _fail) {
        if (mode == _input && testlibMode == _validator && lastLine != -1)
            message += " (" + name + ", line " + to_string(lastLine) + ")";
        else
            message += " (" + name + ")";
        result = _fail;
    }

    __testlib_quit(result, message);
}

TESTLIB_NORETURN void InStream::quitf(TResult result, const char *msg, ...) {
    va_list ap;
    va_start(ap, msg);
    string message = __testlib_vformat(msg, ap);
    va_end(ap);
    InStream::quit(result, message.c_str());
}

void InStream::readEof() {
    lastLine = reader->getLine();
    if (!eof())
        quit(_pe, "Expected EOF");

    if (TestlibFinalizeGuard::alive && this == &inf)
        testlibFinalizeGuard.readEofCount++;
}

static void __testlib_ensuresPreconditions() {
    // testlib assumes these sizes, the random values depend on them
    static_assert(sizeof(int) == 4, "testlib assumes sizeof(int) == 4");
    static_assert(INT_MAX == 2147483647, "testlib assumes INT_MAX == 2147483647");
    static_assert(sizeof(long long) == 8, "testlib assumes sizeof(long long) == 8");
    static_assert(sizeof(double) == 8, "testlib assumes sizeof(double) == 8");
}

/* Call it first in the generator: the command line chooses the random seed. */
void registerGen(int argc, char *argv[], int randomGeneratorVersion) {
    if (randomGeneratorVersion < 0 || randomGeneratorVersion > 1)
        quitf(_fail, "Random generator version is expected to be 0 or 1.");
    random_t::version = randomGeneratorVersion;

    __testlib_ensuresPreconditions();
    TestlibFinalizeGuard::registered = true;

    testlibMode = _generator;
    __testlib_set_binary(stdin);
    rnd.setSeed(argc, argv);
}

/* Call it first in the validator: the test is read from stdin (the arguments are ignored). */
void registerValidation(int, char *[]) {
    __testlib_ensuresPreconditions();
    TestlibFinalizeGuard::registered = true;

    testlibMode = _validator;

    __testlib_set_binary(stdin);
    __testlib_set_binary(stdout);
    __testlib_set_binary(stderr);

    inf.init(stdin, "stdin", _input);
    inf.strict = true;
}

TestlibFinalizeGuard::~TestlibFinalizeGuard() {
    bool _alive = alive;
    alive = false;

    if (_alive) {
        const char *problem = NULL;
        if (testlibMode == _validator && readEofCount == 0 && quitCount == 0)
            problem = "Validator must end with readEof call.";
        if (!registered)
            problem = "Call register-function in the first line of the main (registerGen or registerValidation)";
        if (problem != NULL) {
            // the program is already exiting, so it must not call exit() again
            __testlib_textColor(__testlib_LightRed);
            fprintf(stderr, "FAIL ");
            __testlib_textColor(__testlib_LightGray);
            fprintf(stderr, "%s\n", problem);
            fflush(NULL);
            _Exit(3);
        }
    }
}

TestlibFinalizeGuard testlibFinalizeGuard;

} // namespace testgen_testlib

#endif
