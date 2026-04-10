#include "DashboardService.h"
#include <iostream>
#include <iomanip>

using namespace std;

DashboardService::DashboardService(DBConnection& dbConn) {
    this->db = &dbConn;
}

void DashboardService::searchProject(string keyword) {
    PGconn* conn = db->getConn();

    // 1. Basic Project Info
    string sql = "SELECT project_id, ship_name, ship_type, contract_date, delivery_due_date, project_status "
                 "FROM ShipProject WHERE CAST(project_id AS TEXT) = '" + keyword + "' OR ship_name = '" + keyword + "'";
    
    PGresult* res = PQexec(conn, sql.c_str());
    if (PQntuples(res) == 0) {
        cout << "Project not found." << endl;
        PQclear(res);
        return;
    }

    string projectId = PQgetvalue(res, 0, 0); 
    cout << "\n========== [Project Basic Info] ==========" << endl;
    cout << "ID: " << projectId << " | Ship Name: " << PQgetvalue(res, 0, 1) << endl;
    cout << "Type: " << PQgetvalue(res, 0, 2) << " | Status: " << PQgetvalue(res, 0, 5) << endl;
    cout << "Contract Date: " << PQgetvalue(res, 0, 3) << " | Delivery Due Date: " << PQgetvalue(res, 0, 4) << endl;
    PQclear(res);

    // 2. Cost Info
    string sqlCost = "SELECT SUM(pol.order_qty * pol.ordered_unit_price) "
                     "FROM PurchaseOrder po JOIN PurchaseOrderLine pol ON po.po_id = pol.poNum "
                     "WHERE po.projectNum = " + projectId;
    res = PQexec(conn, sqlCost.c_str());
    string totalCost = PQgetvalue(res, 0, 0) ? PQgetvalue(res, 0, 0) : "0";
    cout << "\n> Total Order Cost: " << totalCost << " KRW" << endl;
    PQclear(res);

    string sqlTop3 = "SELECT s.supplier_name, SUM(pol.order_qty * pol.ordered_unit_price) as total "
                     "FROM PurchaseOrder po "
                     "JOIN PurchaseOrderLine pol ON po.po_id = pol.poNum "
                     "JOIN Supplier s ON po.supplierNum = s.supplier_id "
                     "WHERE po.projectNum = " + projectId + " "
                     "GROUP BY s.supplier_id, s.supplier_name "
                     "ORDER BY total DESC LIMIT 3";
    
    res = PQexec(conn, sqlTop3.c_str());
    int rows = PQntuples(res);
    
    if (rows > 0) {
        cout << "\n> Top 3 Suppliers (by Order Amount):" << endl;
        for (int i = 0; i < rows; i++) {
            cout << "  " << (i + 1) << ". " << PQgetvalue(res, i, 0) 
                 << ": " << PQgetvalue(res, i, 1) << " KRW" << endl;
        }
    } else {
        cout << "\n> Top 3 Suppliers: No order history yet." << endl;
    }
    PQclear(res);

    // 3. Carbon Info
    string sqlCarbon = "SELECT emission_type, SUM(amount_co2) FROM Carbon_Emission "
                       "WHERE projectNum = " + projectId + " GROUP BY emission_type";   
    res = PQexec(conn, sqlCarbon.c_str());
    
    double totalCarbon = 0;
    cout << "\n> Carbon Emission (By Type):" << endl;
    for (int i = 0; i < PQntuples(res); i++) {
        string type = PQgetvalue(res, i, 0);
        double amount = atof(PQgetvalue(res, i, 1));
        totalCarbon += amount;
        cout << "  - " << type << ": " << amount << " kgCO2e" << endl;
    }
    cout << "  = Total Project Emission: " << totalCarbon << " kgCO2e" << endl;
    PQclear(res);

    // 4. KPI
    double costVal = atof(totalCost.c_str());
    if (costVal > 0) {
        cout << "\n> KPI (Carbon Intensity): " << fixed << setprecision(4) 
             << (totalCarbon / costVal) * 1000000 << " (kgCO2e / Million KRW)" << endl;
    }
    cout << "==========================================" << endl;
}