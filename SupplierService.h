#ifndef SUPPLIERSERVICE_H
#define SUPPLIERSERVICE_H

#include "DBConnection.h"
#include "Logger.h"

class SupplierService {
private:
    DBConnection* db;
    Logger* logger;

    // 내부적으로 사용하는 상세 조회 함수
    void showSupplierDetail(int supplierId);

public:
    SupplierService(DBConnection& dbConn, Logger& loggerRef);

    // 메인 기능: 목록 조회 및 필터링 -> 상세 조회로 연결
    void listSuppliers();
};

#endif