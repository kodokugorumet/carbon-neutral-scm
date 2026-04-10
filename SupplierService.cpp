#include "SupplierService.h"
#include <iostream>
#include <iomanip>
#include <string>
#include <algorithm> // for transform

using namespace std;

SupplierService::SupplierService(DBConnection& dbConn, Logger& loggerRef) {
    this->db = &dbConn;
    this->logger = &loggerRef;
}

void SupplierService::listSuppliers() {
    PGconn* conn = db->getConn();
    
    // 1. 필터 입력
    string esgFilter;
    double minDelay = 0.0;
    double maxDelay = 100.0;

    cout << "\n========== [Supplier Analysis] ==========" << endl;
    cout << "Filter by ESG Rating (Enter A, B, C... or press Enter for All): ";
    if (cin.peek() == '\n') cin.ignore(); 
    getline(cin, esgFilter);

    cout << "Filter by Delay Rate (%)\n";
    cout << " - Min Delay Rate (Default: 0): "; 
    if (cin.peek() == '\n') { 
        minDelay = 0.0; cin.ignore(); 
    } else {
        cin >> minDelay; cin.ignore(1000, '\n');
    }

    cout << " - Max Delay Rate (Default: 100): ";
    if (cin.peek() == '\n') {
        maxDelay = 100.0; cin.ignore();
    } else {
        cin >> maxDelay; cin.ignore(1000, '\n');
    }

    // 2. 목록 조회 쿼리
    string sql = "SELECT s.supplier_id, s.supplier_name, s.country, s.esg_rating, "
                 "       COALESCE(SUM(pol.order_qty * pol.ordered_unit_price), 0) as total_amt, "
                 "       (CAST(COUNT(CASE WHEN d.delivery_status='Delayed' THEN 1 END) AS FLOAT) / "
                 "        NULLIF(COUNT(d.delivery_id), 0)) * 100 as delay_rate "
                 "FROM Supplier s "
                 "LEFT JOIN PurchaseOrder po ON s.supplier_id = po.supplierNum "
                 "LEFT JOIN PurchaseOrderLine pol ON po.po_id = pol.poNum "
                 "LEFT JOIN Delivery d ON po.po_id = d.poNum "
                 "GROUP BY s.supplier_id, s.supplier_name, s.country, s.esg_rating ";

    string havingClause = "HAVING 1=1 ";
    if (!esgFilter.empty()) havingClause += "AND s.esg_rating = '" + esgFilter + "' ";
    havingClause += "AND COALESCE((CAST(COUNT(CASE WHEN d.delivery_status='Delayed' THEN 1 END) AS FLOAT) / "
                    "NULLIF(COUNT(d.delivery_id), 0)) * 100, 0) BETWEEN " + to_string(minDelay) + " AND " + to_string(maxDelay);

    sql += havingClause + " ORDER BY s.supplier_id ASC";

    PGresult* res = PQexec(conn, sql.c_str());

    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        logger->log(ERROR, "Failed to fetch supplier list");
        PQclear(res);
        return;
    }

    int rows = PQntuples(res);
    if (rows == 0) {
        cout << "\nNo suppliers found matching the condition." << endl;
        PQclear(res);
        return;
    }

    // 3. 목록 출력
    cout << "\n------------------------------------------------------------------------" << endl;
    cout << left << setw(5) << "ID" << setw(20) << "Name" << setw(10) << "Country" 
         << setw(5) << "ESG" << setw(15) << "Total Order" << setw(10) << "Delay(%)" << endl;
    cout << "------------------------------------------------------------------------" << endl;

    for (int i = 0; i < rows; i++) {
        string delayStr = PQgetisnull(res, i, 5) ? "0" : PQgetvalue(res, i, 5);
        size_t dot = delayStr.find('.');
        if (dot != string::npos) delayStr = delayStr.substr(0, dot + 2);

        cout << left << setw(5) << PQgetvalue(res, i, 0)
             << setw(20) << PQgetvalue(res, i, 1)
             << setw(10) << PQgetvalue(res, i, 2)
             << setw(5) << PQgetvalue(res, i, 3)
             << setw(15) << PQgetvalue(res, i, 4)
             << setw(10) << (delayStr + "%") << endl;
    }
    cout << "------------------------------------------------------------------------" << endl;
    PQclear(res);

    // 4. 상세 조회 루프
    while (true) {
        int targetId;
        cout << "\nSelect Supplier ID to view Details [0 to Exit]: ";
        if (!(cin >> targetId)) {
             cin.clear(); cin.ignore(1000, '\n');
             targetId = 0; 
        }

        if (targetId == 0) break;
        showSupplierDetail(targetId);
    }
}

// 상세 조회 함수
void SupplierService::showSupplierDetail(int supplierId) {
    PGconn* conn = db->getConn();
    int currentPage = 1;
    const int pageSize = 5; // 페이지당 5개씩

    while (true) {
        // Offset 계산: (페이지번호 - 1) * 페이지크기
        int offset = (currentPage - 1) * pageSize;

        // 페이징 쿼리 (LIMIT, OFFSET 사용)
        string sql = "SELECT po.po_id, po.order_date, po.order_status, "
                     "       COALESCE(d.delivery_status, 'Not Shipped') as del_status "
                     "FROM PurchaseOrder po "
                     "LEFT JOIN Delivery d ON po.po_id = d.poNum "
                     "WHERE po.supplierNum = " + to_string(supplierId) + " "
                     "ORDER BY po.order_date DESC "
                     "LIMIT " + to_string(pageSize) + " OFFSET " + to_string(offset);

        PGresult* res = PQexec(conn, sql.c_str());
        
        if (PQresultStatus(res) != PGRES_TUPLES_OK) {
            cout << "Failed to load details." << endl;
            PQclear(res);
            return;
        }

        int rows = PQntuples(res);

        // 데이터가 없는 경우 처리
        if (rows == 0) {
            if (currentPage > 1) {
                cout << "\n>> No more records found. Going back to previous page." << endl;
                currentPage--; // 이전 페이지로 복귀
                PQclear(res);
                continue; // 다시 조회
            } else {
                cout << "\n>> No order history found for this supplier." << endl;
                PQclear(res);
                break; // 루프 종료
            }
        }

        // 테이블 출력
        cout << "\n>> [Detail View] Supplier ID: " << supplierId 
             << " | Page: " << currentPage << endl;
        cout << "   " << left << setw(10) << "PO ID" << setw(15) << "Date" 
             << setw(15) << "PO Status" << setw(15) << "Delivery" << endl;
        cout << "   -------------------------------------------------------" << endl;
        
        for (int i = 0; i < rows; i++) {
            cout << "   " << left << setw(10) << PQgetvalue(res, i, 0)
                 << setw(15) << PQgetvalue(res, i, 1)
                 << setw(15) << PQgetvalue(res, i, 2)
                 << setw(15) << PQgetvalue(res, i, 3) << endl;
        }
        cout << "   -------------------------------------------------------" << endl;
        
        PQclear(res);

        // 페이징 메뉴 (다음/이전)
        cout << "   [N]ext Page  [P]rev Page  [0] Back to List" << endl;
        cout << "   Select: ";
        char cmd;
        cin >> cmd;

        if (cmd == '0') {
            break; // 상세 조회 종료
        } 
        else if (cmd == 'N' || cmd == 'n') {
            currentPage++; // 다음 페이지
        } 
        else if (cmd == 'P' || cmd == 'p') {
            if (currentPage > 1) {
                currentPage--; // 이전 페이지
            } else {
                cout << "   >> This is the first page." << endl;
            }
        }
    }
}