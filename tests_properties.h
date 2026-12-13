/* test names, tests_properties.txt and safe renames, for the generator, the checker and the test manager
   tests_properties.txt: line k+1 is test k (<program> <test name> <parameters...> [orig:N] [try:T]), then an empty
   line and the tests without a number; a test is numbered when it is named <name>.<number>.<extension> */
#ifndef TESTS_PROPERTIES_H
#define TESTS_PROPERTIES_H
#include<iostream>
#include<fstream>
#include<string>
#include<vector>
#include<map>
#include<set>
#include<cstdio>
#include<cctype>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include<windows.h>
#endif
#include "run_solution.h"
using namespace std;
vector <string> tg_words (const string& s) {
    vector <string> words;
    string w;
    for (char c : s) {
        if (isspace((unsigned char)c)!=0) {
            if (w.empty()==false) words.push_back(w);
            w.clear();
        }
        else w+=c;
    }
    if (w.empty()==false) words.push_back(w);
    return words;
}
string tg_join (const vector <string>& words) {
    string s;
    for (unsigned int i=0; i<words.size(); i++) {
        if (i!=0) s+=" ";
        s+=words[i];
    }
    return s;
}
// only digits, few enough for an int
bool tg_is_number (const string& s) {
    if ((s.empty()==true)||(s.size()>9)) return false;
    for (char c : s) {
        if (isdigit((unsigned char)c)==0) return false;
    }
    return true;
}
bool tg_file_exists (const string& name) {
    FILE* f=fopen(name.c_str(),"rb");
    if (f==NULL) return false;
    fclose(f);
    return true;
}
// the position after the last folder separator
size_t tg_name_start (const string& s) {
    size_t pos=s.find_last_of("/\\");
    return (pos==string::npos?0:pos+1);
}
// the number between the last two dots of the file name
bool tg_number_part (const string& name, size_t& from, size_t& len) {
    size_t start=tg_name_start(name),last=name.rfind('.');
    if ((last==string::npos)||(last<=start)) return false;
    size_t prv=name.rfind('.',last-1);
    if ((prv==string::npos)||(prv<start)) return false;
    from=prv+1; len=last-from;
    return tg_is_number(name.substr(from,len));
}
// -1 when the name has no number
int get_test_number (const string& name) {
    size_t from,len;
    if (tg_number_part(name,from,len)==false) return -1;
    return stoi(name.substr(from,len));
}
// keeps the zero padding
string change_test_number (const string& name, int number) {
    size_t from,len;
    if (tg_number_part(name,from,len)==false) return name;
    string digits=to_string(number);
    if (digits.size()<len) digits=string(len-digits.size(),'0')+digits;
    return name.substr(0,from)+digits+name.substr(from+len);
}
// replaces the extension (dots in the folder names are ignored)
string change_extension (const string& s, const string& ext) {
    size_t start=tg_name_start(s),dot=s.rfind('.');
    if ((dot==string::npos)||(dot<start)) return s+"."+ext;
    return s.substr(0,dot+1)+ext;
}
// 1 - yes, 0 - no, -1 - no answer (end of input)
int tg_ask (const string& question) {
    cout << question << " (y/n) " << flush;
    string line;
    while (getline(cin,line)) {
        vector <string> w=tg_words(line);
        if (w.empty()==false) {
            char c=(char)tolower((unsigned char)w[0][0]);
            if (c=='y') return 1;
            if (c=='n') return 0;
        }
        cout << "Please answer with y or n: " << flush;
    }
    cout << "\nNo answer." << endl ;
    return -1;
}

// renames without overwriting (rename on Linux replaces an existing file)
bool tg_rename (const string& from, const string& to, vector <pair <string, string>>& done) {
    if ((tg_file_exists(to)==true)||(rename(from.c_str(),to.c_str())!=0)) {
        cout << "Could not rename " << from << " to " << to << "!\n";
        return false;
    }
    done.push_back({from, to});
    return true;
}
void tg_undo (vector <pair <string, string>>& done) {
    for (auto it=done.rbegin(); it!=done.rend(); it++) {
        rename(it->second.c_str(),it->first.c_str());
    }
    done.clear();
}
// renames, replacing an existing file
bool tg_replace (const string& from, const string& to) {
#ifdef _WIN32
    return MoveFileExA(from.c_str(),to.c_str(),MOVEFILE_REPLACE_EXISTING)!=0;
#else
    return rename(from.c_str(),to.c_str())==0;
#endif
}
// renames all files at once, so a file can take the name of another moved one; missing files are skipped, nothing
// else is overwritten and a failure undoes everything; done is for a later tg_undo
bool tg_move_files (const vector <pair <string, string>>& moves, vector <pair <string, string>>& done) {
    vector <pair <string, string>> todo;
    set <string> from,to;
    for (auto& m : moves) {
        if ((m.first!=m.second)&&(tg_file_exists(m.first)==true)) {
            todo.push_back(m);
            from.insert(m.first);
        }
    }
    for (auto& m : todo) {
        if (to.insert(m.second).second==false) {
            cout << "Two files would be renamed to " << m.second << "! Nothing was changed.\n";
            return false;
        }
        if ((from.count(m.second)==0)&&(tg_file_exists(m.second)==true)) {
            cout << "Can't rename " << m.first << " to " << m.second << ": it exists, but isn't one of the renamed files. Nothing was changed.\n";
            return false;
        }
    }
    // through temporary names, so the order doesn't matter
    for (int step=0; step<2; step++) {
        for (auto& m : todo) {
            string tmp=m.first+".tg_move";
            bool ok=(step==0?tg_rename(m.first,tmp,done):tg_rename(tmp,m.second,done));
            if (ok==false) {
                tg_undo(done);
                cout << "The renames were undone. Nothing was changed.\n";
                return false;
            }
        }
    }
    for (auto& m : todo) {
        cout << "Renamed " << m.first << " to " << m.second << "\n";
    }
    return true;
}

struct tests_properties {
    map <int, vector <string>> numbered; // test number -> its line split into words
    vector <vector <string>> unnumbered;
    // false if the file can't be opened; quiet - no warnings
    bool read (const string& file="tests_properties.txt", bool quiet=false) {
        numbered.clear();
        unnumbered.clear();
        ifstream fin(file);
        if (fin.is_open()==false) return false;
        string line;
        while (getline(fin,line)) {
            vector <string> w=tg_words(line);
            if (w.size()<2) continue;
            int num=get_test_number(w[1]);
            if (num==-1) unnumbered.push_back(w);
            else {
                if ((numbered.count(num)>0)&&(quiet==false)) {
                    cout << "Warning: " << file << " has two lines for test " << num << ", dropping\n  " << tg_join(numbered[num]) << "\n";
                }
                numbered[num]=w;
            }
        }
        return true;
    }
    // through a temporary file
    bool write (const string& file="tests_properties.txt") const {
        string tmp=file+".tmp";
        ofstream fout(tmp,ios::binary|ios::trunc);
        if (numbered.empty()==false) {
            for (int i=0; i<=numbered.rbegin()->first; i++) {
                auto it=numbered.find(i);
                if (it!=numbered.end()) fout << tg_join(it->second);
                fout << "\n";
            }
        }
        fout << "\n";
        for (auto& w : unnumbered) {
            fout << tg_join(w) << "\n";
        }
        fout.close();
        if ((fout.fail()==true)||(tg_replace(tmp,file)==false)) {
            remove(tmp.c_str());
            cout << "Could not write " << file << "!\n";
            return false;
        }
        return true;
    }
    // "" when the test isn't recorded
    string name (int number) const {
        auto it=numbered.find(number);
        return (it==numbered.end()?"":it->second[1]);
    }
    // the numbered tests in order, then the others
    vector <string> names () const {
        vector <string> res;
        for (auto& t : numbered) {
            res.push_back(t.second[1]);
        }
        for (auto& w : unnumbered) {
            res.push_back(w[1]);
        }
        return res;
    }
    // the recorded line without the test name
    static vector <string> command (const vector <string>& record) {
        vector <string> res={record[0]};
        res.insert(res.end(),record.begin()+2,record.end());
        return res;
    }
};

// a file with exactly the recorded command of a test (WRITE_ONLY_COMMAND) is generated into in.txt and "in.txt" is
// returned; another file is returned as it is; "" - the generation failed (error says why)
string tg_full_test (const string& input, string& error) {
    error.clear();
    ifstream fin(input,ios::binary);
    if (fin.is_open()==false) return input;
    vector <char> buf(4096);
    fin.read(buf.data(),buf.size());
    if (fin.gcount()==(streamsize)buf.size()) return input; // a command is short
    vector <string> words=tg_words(string(buf.data(),(size_t)fin.gcount()));
    fin.close();
    if (words.empty()==true) return input;
    tests_properties props;
    props.read("tests_properties.txt",true);
    vector <vector <string>> records;
    for (auto& t : props.numbered) {
        records.push_back(t.second);
    }
    records.insert(records.end(),props.unnumbered.begin(),props.unnumbered.end());
    for (auto& r : records) {
        if (tests_properties::command(r)!=words) continue;
#ifdef _WIN32
        const string null_device="NUL";
#else
        const string null_device="/dev/null";
#endif
        remove("in.txt");
        run_result res=run_program(program_path(r[0]),{},input,null_device);
        if ((res.started==false)||(res.ok==false)||(tg_file_exists("in.txt")==false)) {
            error=r[0]+" could not generate the test from "+input+" ("+res.status+")";
            return "";
        }
        return "in.txt";
    }
    return input;
}
#endif
