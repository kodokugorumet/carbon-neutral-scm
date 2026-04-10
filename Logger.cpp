#include "Logger.h"
#include <iostream>
#include <ctime>
#include <iomanip>

using namespace std;

Logger::Logger(const string& filename) {
    logFile.open(filename, ios::app);
}

Logger::~Logger() {
    if (logFile.is_open()) logFile.close();
}

string Logger::getCurrentTime() {
    auto now = time(nullptr);
    auto tm = *localtime(&now);
    char buf[80];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm);
    return string(buf);
}

void Logger::log(LogLevel level, const string& message) {
    string levelStr = (level == INFO) ? "INFO" : "ERROR";
    string logMsg = "[" + getCurrentTime() + "] [" + levelStr + "] " + message;

    if (logFile.is_open()) {
        logFile << logMsg << endl;
        logFile.flush();
    }

    if (level == ERROR) cerr << logMsg << endl;
    else cout << logMsg << endl;
}