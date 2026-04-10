#include "OrderService.h"
#include <iostream>
#include <string>
#include <libpq-fe.h>

using namespace std;

OrderService::OrderService(DBConnection& dbConn, Logger& loggerRef) {
    this->db = &dbConn;
    this->logger = &loggerRef;
}

void OrderService::processOrder() {
    // 프로젝트ID, 공급업체ID, 창고ID, 부품 목록, 창고 입력
    int projectId, supplierId, warehouseId;
    string engineerName;
    vector<OrderItem> items;

    cout << "\n=== New Order Registration (Transaction) ===" << endl;
    cout << "Project ID: "; 
    if (!(cin >> projectId)) { cin.clear(); cin.ignore(1000, '\n'); return; }

    cout << "Supplier ID: "; 
    if (!(cin >> supplierId)) { cin.clear(); cin.ignore(1000, '\n'); return; }

    cout << "Warehouse ID (for initial delivery): "; 
    if (!(cin >> warehouseId)) { cin.clear(); cin.ignore(1000, '\n'); return; }

    cout << "Engineer Name: "; 
    cin >> engineerName;

    // 발주 항목 입력 루프
    while (true) {
        OrderItem item;
        cout << "\n[Add Item] Part ID (Enter 0 to finish): ";
        if (!(cin >> item.partId)) { cin.clear(); cin.ignore(1000, '\n'); continue; }
        
        if (item.partId == 0) break;

        cout << "Quantity: "; cin >> item.qty;
        cout << "Unit Price: "; cin >> item.price;
        items.push_back(item);
    }

    if (items.empty()) {
        cout << "No items added. Transaction cancelled." << endl;
        return;
    }

    PGconn* conn = db->getConn();
    PGresult* res = nullptr;

    // [트랜잭션 시작]
    logger->log(INFO, "Transaction START: New Order Processing");
    res = PQexec(conn, "BEGIN");
    if (PQresultStatus(res) != PGRES_COMMAND_OK) {
        logger->log(ERROR, "Failed to start transaction");
        PQclear(res);
        return;
    }
    PQclear(res);

    try {
        // 1. PurchaseOrder 생성 (INSERT)
        string sqlPO = "INSERT INTO PurchaseOrder (projectNum, supplierNum, order_date, order_status, engineer_name) "
                       "VALUES (" + to_string(projectId) + ", " + to_string(supplierId) + ", CURRENT_DATE, 'Request', '" + engineerName + "') "
                       "RETURNING po_id";
        
        res = PQexec(conn, sqlPO.c_str());
        if (PQresultStatus(res) != PGRES_TUPLES_OK) throw runtime_error("Failed to insert PurchaseOrder");
        
        int newPoId = atoi(PQgetvalue(res, 0, 0)); // 생성된 PO ID 획득
        PQclear(res);

        // 2. 초기 납품(Delivery) 자동 생성
        string sqlDel = "INSERT INTO Delivery (poNum, actual_arrival_date, delivery_status) "
                        "VALUES (" + to_string(newPoId) + ", CURRENT_DATE, 'Normal') "
                        "RETURNING delivery_id";
        
        res = PQexec(conn, sqlDel.c_str());
        if (PQresultStatus(res) != PGRES_TUPLES_OK) throw runtime_error("Failed to create Initial Delivery record");

        int newDelId = atoi(PQgetvalue(res, 0, 0)); // 생성된 Delivery ID 획득
        PQclear(res);

        // 3. 항목별 반복 처리 (Line 삽입 -> DeliveryItem 삽입 -> 재고 반영)
        for (const auto& item : items) {
            // 3-1. PurchaseOrderLine 삽입
            string sqlLine = "INSERT INTO PurchaseOrderLine (poNum, partNum, order_qty, ordered_unit_price) "
                             "VALUES (" + to_string(newPoId) + ", " + to_string(item.partId) + ", " 
                             + to_string(item.qty) + ", " + to_string(item.price) + ")";
            
            res = PQexec(conn, sqlLine.c_str());
            if (PQresultStatus(res) != PGRES_COMMAND_OK) throw runtime_error("Failed to insert Order Line");
            PQclear(res);

            // 3-2. DeliveryItem 삽입 (초기 납품 수량 = 발주 수량의 50%) 
            int deliveredQty = item.qty / 2; // 정수 나눗셈 (50%)
            
            string sqlDelItem = "INSERT INTO DeliveryItem (deliveryNum, partNum, delivered_qty) "
                                "VALUES (" + to_string(newDelId) + ", " + to_string(item.partId) + ", " + to_string(deliveredQty) + ")";
            
            res = PQexec(conn, sqlDelItem.c_str());
            if (PQresultStatus(res) != PGRES_COMMAND_OK) throw runtime_error("Failed to insert Delivery Item");
            PQclear(res);

            // 3-3. 재고(Inventory) 반영
            string sqlInv = "INSERT INTO Inventory (warehouseNum, partNum, current_qty) "
                            "VALUES (" + to_string(warehouseId) + ", " + to_string(item.partId) + ", " + to_string(deliveredQty) + ") "
                            "ON CONFLICT (warehouseNum, partNum) "
                            "DO UPDATE SET current_qty = Inventory.current_qty + EXCLUDED.current_qty";
            
            res = PQexec(conn, sqlInv.c_str());
            if (PQresultStatus(res) != PGRES_COMMAND_OK) throw runtime_error("Failed to update Inventory");
            PQclear(res);
        }

        // 4. 트랜잭션 커밋 (성공 시)
        res = PQexec(conn, "COMMIT");
        PQclear(res);

        logger->log(INFO, "Transaction COMMIT: Order & Delivery Created (PO ID: " + to_string(newPoId) + ")");
        cout << "\n*** Order Registration Completed Successfully! ***" << endl;
        cout << " -> Created PO ID: " << newPoId << endl;
        cout << " -> Created Initial Delivery ID: " << newDelId << endl;

    } catch (const exception& e) {
        // 5. 트랜잭션 롤백 (오류 발생 시)
        // 오류가 발생하면 지금까지의 모든 DB 변경사항(INSERT)을 취소함
        PQexec(conn, "ROLLBACK");
        if (res) PQclear(res);

        logger->log(ERROR, "Transaction ROLLBACK: " + string(e.what()));
        cout << "\n!!! Order Registration Failed: " << e.what() << " !!!" << endl;
        cout << " -> All changes have been rolled back." << endl;
    }
}