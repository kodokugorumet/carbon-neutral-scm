#ifndef DBCONNECTION_H
#define DBCONNECTION_H

#include <libpq-fe.h>
#include <string>
#include "Config.h"
#include "Logger.h"

class DBConnection {
private:
    PGconn* conn;
    std::string conninfo;
    Logger* logger;
public:
    DBConnection(Config& config, Logger& loggerRef);
    ~DBConnection();
    void connect();
    void disconnect();
    PGconn* getConn();
    bool isConnected();
};

#endif