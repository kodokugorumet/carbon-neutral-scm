#include <iostream>
#include "Config.h"
#include "Logger.h"
#include "DBConnection.h"
#include "DashboardService.h"
#include "OrderService.h"
#include "SupplierService.h"

using namespace std;

int main() {
    Logger logger("app.log");
    logger.log(INFO, "System Started");

    Config config;
    try { config.load("Config.txt"); }
    catch (exception& e) {
        logger.log(INFO, "Config Load Failed");
        cerr << "Config Load Failed: " << e.what() << endl;
        return 1;
    }

    DBConnection db(config, logger);
    try { db.connect(); }
    catch (exception& e) { return 1; }

    DashboardService dashboard(db);
    OrderService orderService(db, logger);
    SupplierService supplierService(db, logger);

    while (true) {
        cout << "\n--- Carbon Neutral SCM System ---" << endl;
        cout << "1. Project Dashboard" << endl;
        cout << "2. New Order (Transaction)" << endl;
        cout << "3. Supplier Analysis" << endl;
        cout << "0. Exit" << endl;
        cout << "Select: ";
        
        int choice;
        cin >> choice;

        if (choice == 0) break;
        else if (choice == 1) {
            string key;
            cout << "Enter Project ID or Ship Name: "; cin >> key;
            dashboard.searchProject(key);
        }
        else if (choice == 2) orderService.processOrder();
        else if (choice == 3) supplierService.listSuppliers();
        else cout << "Invalid Input" << endl;
    }

    logger.log(INFO, "System Exit");
    return 0;
}