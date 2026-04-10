#include "DBConnection.h"
#include <iostream>

using namespace std;

DBConnection::DBConnection(Config& config, Logger& loggerRef) {
    this->logger = &loggerRef;
    conn = nullptr;
    conninfo = "host=" + config.get("host") + " port=" + config.get("port") +
               " dbname=" + config.get("dbname") + " user=" + config.get("user") +
               " password=" + config.get("password");
}

DBConnection::~DBConnection() {
    disconnect();
}

void DBConnection::disconnect() {
    if (conn) {
        PQfinish(conn);
        conn = nullptr;
    }
}

void DBConnection::connect() {
    conn = PQconnectdb(conninfo.c_str());
    if (PQstatus(conn) != CONNECTION_OK) {
        string errMsg = PQerrorMessage(conn);
        logger->log(ERROR, "DB Connection Failed: " + errMsg);
        disconnect();
        throw runtime_error("DB Connection Failed");
    }
    logger->log(INFO, "DB Connected Successfully");
}

PGconn* DBConnection::getConn() { return conn; }
bool DBConnection::isConnected() { return conn != nullptr; }