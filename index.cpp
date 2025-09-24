#include<bits/stdc++.h>
#include<thread>
#include<chrono>
#include<mutex>
#include<filesystem>
#include<condition_variable>

using namespace std;
namespace fs = filesystem;
enum class LogLevel{
    DEBUG,
    INFO,
    WARNING,
    ERROR
};

class LoggerSystem{
private:
    string toString(LogLevel level){
        if(level == LogLevel::DEBUG){
            return "debug";
        }
        if(level == LogLevel::INFO){
            return "info";
        }
        if(level == LogLevel::WARNING){
            return "warning";
        }
        return "error";
    }
    mutex mtx;
    condition_variable cv;
    bool running = true;
    queue<string> qu;
    thread backgroundThread;

public:

    LoggerSystem(){
        backgroundThread = thread(&LoggerSystem::backgroundProcess, this);
    }
    void log(LogLevel level, const string& message){
        time_t now = time(nullptr);
        char buf[30];
        strftime(buf, sizeof(buf), "%Y-%m-%d %H-%M-%S", localtime(&now));
        {   
            unique_lock<mutex> lock(mtx);
            string readableLog = string(buf)+" "+toString(level)+" "+message+"\n";
            qu.emplace(readableLog);
            cout<<readableLog;
        }
        cv.notify_one();
    }
    void backgroundProcess(){
        while(running || !qu.empty()){
            {
                unique_lock<mutex> lock(mtx);
                cv.wait(lock, [this]{return !running || !qu.empty();});
                fs::path logPath = fs::path(".")/"log.txt";
                ofstream of(logPath, ios::app);
                while(!qu.empty()){
                    string data = qu.front();
                    qu.pop();
                    of << data;
                }
                of.close();
            }
        }
    }
    ~LoggerSystem(){
        {
            unique_lock<mutex> lock(mtx);
            running = false;
        }
        cv.notify_one();
        if(backgroundThread.joinable()){
            backgroundThread.join();
        }
    }
};

void threadFunction(LoggerSystem& logger, LogLevel level, const string& message){
    for(int i=1;i<=5;i++){
        string threadMessage = message + "log" + to_string(i);
        logger.log(level, threadMessage);
        this_thread::sleep_for(chrono::seconds(1));
    }
}

int main(){
    LoggerSystem logger;

    thread t1(threadFunction, ref(logger), LogLevel::INFO, "Thread1");
    thread t2(threadFunction, ref(logger), LogLevel::INFO, "Thread2");

    t1.join();
    t2.join();

    return 0;
}