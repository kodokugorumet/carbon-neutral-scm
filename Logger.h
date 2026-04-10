#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <fstream>

enum LogLevel { INFO, ERROR };

class Logger {
private:
    std::ofstream logFile;
    std::string getCurrentTime();
public:
    Logger(const std::string& filename);
    ~Logger();
    void log(LogLevel level, const std::string& message);
};

#endif