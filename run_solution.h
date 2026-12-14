// runs programs directly (not through a shell), so the exit code and the times are their own
#ifndef RUN_SOLUTION_H
#define RUN_SOLUTION_H
#include<string>
#include<vector>
#include<chrono>
#include<cstdio>
#include<cstdlib>
#include<cstring>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include<windows.h>
#else
#include<cerrno>
#include<fcntl.h>
#include<unistd.h>
#include<sys/resource.h>
#include<sys/wait.h>
#endif
using namespace std;
struct run_result {
    bool started;       // false - it couldn't start (status says why)
    bool ok;            // it exited successfully
    string status; // its exit code or the signal that killed it
    double cpu, wall;   // seconds; cpu<0 - unknown
};
// ..\solutions\name.exe on Windows, ../solutions/name on Linux
inline string solution_path (const string& solution) {
#ifdef _WIN32
    string path="..\\solutions\\"+solution;
    if (solution.find('.')==string::npos) path+=".exe";
    return path;
#else
    return "../solutions/"+solution;
#endif
}
// a program in the testgen folder: name.exe on Windows, ./name on Linux
inline string program_path (string name) {
#ifdef _WIN32
    if (name.find('.')==string::npos) name+=".exe";
    return name;
#else
    if ((name.size()>4)&&(name.compare(name.size()-4,4,".exe")==0)) name.erase(name.size()-4);
    return "./"+name;
#endif
}
inline string run_time_text (const run_result& res) {
    char buf[100];
    if (res.cpu>=0) snprintf(buf,sizeof(buf),"%.3f s CPU, %.3f s in total",res.cpu,res.wall);
    else snprintf(buf,sizeof(buf),"%.3f s in total",res.wall);
    return buf;
}
// runs exe with args, stdin from the file in and stdout to the file out
inline run_result run_program (const string& exe, const vector <string>& args, const string& in, const string& out) {
    run_result res={false, false, "", -1, 0};
    auto beg=chrono::steady_clock::now();
    auto elapsed = [&beg] () {
        return chrono::duration <double>(chrono::steady_clock::now()-beg).count();
    };
#ifdef _WIN32
    SECURITY_ATTRIBUTES sa={sizeof(sa), NULL, TRUE};
    HANDLE fin=CreateFileA(in.c_str(),GENERIC_READ,FILE_SHARE_READ,&sa,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if (fin==INVALID_HANDLE_VALUE) {
        res.status="could not open "+in;
        return res;
    }
    HANDLE fout=CreateFileA(out.c_str(),GENERIC_WRITE,FILE_SHARE_READ,&sa,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if (fout==INVALID_HANDLE_VALUE) {
        CloseHandle(fin);
        res.status="could not create "+out;
        return res;
    }
    STARTUPINFOA si;
    ZeroMemory(&si,sizeof(si));
    si.cb=sizeof(si);
    si.dwFlags=STARTF_USESTDHANDLES;
    si.hStdInput=fin;
    si.hStdOutput=fout;
    si.hStdError=GetStdHandle(STD_ERROR_HANDLE);
    PROCESS_INFORMATION pi;
    string line="\""+exe+"\"";
    for (auto& a : args) {
        line+=" "+a;
    }
    vector <char> buf(line.begin(),line.end());
    buf.push_back(0);
    BOOL started=CreateProcessA(NULL,buf.data(),NULL,NULL,TRUE,0,NULL,NULL,&si,&pi);
    DWORD error=GetLastError();
    CloseHandle(fin);
    CloseHandle(fout);
    if (started==FALSE) {
        res.status="could not run "+exe+" (error "+to_string(error)+")";
        return res;
    }
    WaitForSingleObject(pi.hProcess,INFINITE);
    res.wall=elapsed();
    DWORD code=0;
    GetExitCodeProcess(pi.hProcess,&code);
    FILETIME creation,exited,kernel,user;
    auto seconds = [] (FILETIME t) {
        return ((((unsigned long long)t.dwHighDateTime)<<32)|t.dwLowDateTime)/1e7;
    };
    if (GetProcessTimes(pi.hProcess,&creation,&exited,&kernel,&user)!=FALSE) res.cpu=seconds(kernel)+seconds(user);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    res.started=true;
    res.ok=(code==0);
    char text[40];
    if (code>=0x80000000UL) snprintf(text,sizeof(text),"exit code 0x%08lX",(unsigned long)code);
    else snprintf(text,sizeof(text),"exit code %lu",(unsigned long)code);
    res.status=text;
#else
    // the child writes to the pipe why it couldn't start; a successful exec closes it
    int fds[2];
    if (pipe(fds)!=0) {
        res.status="could not create a pipe";
        return res;
    }
    fcntl(fds[1],F_SETFD,FD_CLOEXEC);
    vector <char*> argv={(char*)exe.c_str()};
    for (auto& a : args) {
        argv.push_back((char*)a.c_str());
    }
    argv.push_back(NULL);
    pid_t pid=fork();
    if (pid<0) {
        close(fds[0]);
        close(fds[1]);
        res.status="could not fork";
        return res;
    }
    if (pid==0) {
        close(fds[0]);
        int info[2]={0, 0};
        int fin=open(in.c_str(),O_RDONLY);
        if (fin<0) info[0]=1;
        else {
            int fout=open(out.c_str(),O_WRONLY|O_CREAT|O_TRUNC,0644);
            if (fout<0) info[0]=2;
            else {
                dup2(fin,0);
                dup2(fout,1);
                close(fin);
                close(fout);
                execv(exe.c_str(),argv.data());
                info[0]=3;
            }
        }
        info[1]=errno;
        if (write(fds[1],info,sizeof(info))<0) _exit(127);
        _exit(127);
    }
    close(fds[1]);
    int info[2]={0, 0};
    ssize_t got;
    do {
        got=read(fds[0],info,sizeof(info));
    } while ((got<0)&&(errno==EINTR));
    close(fds[0]);
    int status=0;
    struct rusage usage;
    while ((wait4(pid,&status,0,&usage)<0)&&(errno==EINTR));
    res.wall=elapsed();
    if (got>0) {
        const char* what[]={"", "could not open ", "could not create ", "could not run "};
        res.status=string(what[info[0]])+(info[0]==1?in:(info[0]==2?out:exe))+": "+strerror(info[1]);
        return res;
    }
    res.started=true;
    res.cpu=usage.ru_utime.tv_sec+usage.ru_utime.tv_usec/1e6+usage.ru_stime.tv_sec+usage.ru_stime.tv_usec/1e6;
    if (WIFEXITED(status)) {
        res.ok=(WEXITSTATUS(status)==0);
        res.status="exit code "+to_string(WEXITSTATUS(status));
    }
    else if (WIFSIGNALED(status)) {
        res.status="killed by signal "+to_string(WTERMSIG(status))+" ("+strsignal(WTERMSIG(status))+")";
    }
    else res.status="stopped";
#endif
    return res;
}
// on Windows a program's "\n" becomes "\r\n" in its output file; this turns it back, so the outputs are the same as on Linux
inline bool unix_line_ends (const string& file) {
#ifdef _WIN32
    FILE* f=fopen(file.c_str(),"rb");
    if (f==NULL) return false;
    string text;
    char buf[65536];
    size_t got;
    while ((got=fread(buf,1,sizeof(buf),f))>0) {
        text.append(buf,got);
    }
    fclose(f);
    size_t len=0;
    for (size_t i=0; i<text.size(); i++) {
        if ((text[i]!='\r')||(i+1==text.size())||(text[i+1]!='\n')) text[len++]=text[i];
    }
    if (len==text.size()) return true;
    f=fopen(file.c_str(),"wb");
    if (f==NULL) return false;
    bool ok=(fwrite(text.data(),1,len,f)==len);
    return (fclose(f)==0)&&(ok==true);
#else
    (void)file;
    return true;
#endif
}
// runs the solution with the argument times.txt; with a prefix the command goes through the shell
inline run_result run_solution (const string& solution, const string& in, const string& out, const string& prefix="") {
    string exe=solution_path(solution);
    run_result res={false, false, "", -1, 0};
    if (prefix.empty()==true) res=run_program(exe,{"times.txt"},in,out);
    else {
        auto beg=chrono::steady_clock::now();
        string line=prefix+"\""+exe+"\" times.txt <\""+in+"\" >\""+out+"\"";
        int code=system(line.c_str());
        res.wall=chrono::duration <double>(chrono::steady_clock::now()-beg).count();
        if (code==-1) {
            res.status="could not start the shell";
            return res;
        }
#ifndef _WIN32
        if (WIFEXITED(code)) code=WEXITSTATUS(code);
#endif
        res.started=true;
        res.ok=(code==0);
        res.status="exit code "+to_string(code);
    }
    if ((res.ok==true)&&(unix_line_ends(out)==false)) {
        res.ok=false;
        res.status="could not rewrite "+out+" with \\n line ends";
    }
    return res;
}
#endif
