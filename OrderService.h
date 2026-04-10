#ifndef ORDERSERVICE_H
#define ORDERSERVICE_H

#include "DBConnection.h"
#include "Logger.h"
#include <vector>

struct OrderItem { int partId; int qty; double price; };

class OrderService {
private:
    DBConnection* db;
    Logger* logger;
public:
    OrderService(DBConnection& dbConn, Logger& loggerRef);
    void processOrder();
};

#endif