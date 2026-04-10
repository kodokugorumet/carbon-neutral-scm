#ifndef DASHBOARDSERVICE_H
#define DASHBOARDSERVICE_H

#include "DBConnection.h"
#include <string>

class DashboardService {
private:
    DBConnection* db;
public:
    DashboardService(DBConnection& dbConn);
    void searchProject(std::string keyword);
};

#endif