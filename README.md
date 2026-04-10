# Carbon Neutral SCM System

> 데이터베이스 학부 과제 - 탄소중립 조선 공급망 관리 시스템

C++과 PostgreSQL(libpq)을 사용한 CLI 기반 공급망 관리 애플리케이션입니다.  
조선 프로젝트의 발주, 납품, 재고, 탄소 배출량을 통합 관리합니다.

## ERD

![ERD](최종%20ERD.png)

## Relational Schema

![Relational Schema](최종%20관계형%20스키마.png)

## Features

### 1. Project Dashboard
- 프로젝트 ID 또는 선박명으로 검색
- 기본 정보, 총 발주 비용, 상위 3개 공급업체 조회
- 탄소 배출량 집계 및 KPI(탄소 집약도) 산출

### 2. New Order (Transaction)
- 발주서(PurchaseOrder) 생성 → 납품(Delivery) 자동 생성 → 발주 항목(Line) 삽입 → 재고(Inventory) 반영
- **트랜잭션** 처리: 오류 발생 시 전체 ROLLBACK
- `INSERT`, `ON CONFLICT DO UPDATE` 활용

### 3. Supplier Analysis
- ESG 등급, 납기 지연율 기반 필터링
- 공급업체 목록 조회 (집계 함수, LEFT JOIN, HAVING)
- 상세 조회: 발주 이력 페이징 (LIMIT/OFFSET)

## Tech Stack

| 구분 | 기술 |
|------|------|
| Language | C++ |
| Database | PostgreSQL |
| DB Library | libpq (PostgreSQL C API) |
| Build | g++ with `-lpq` |

## Project Structure

```
├── main.cpp                 # 메인 진입점 및 메뉴
├── Config.h / Config.cpp    # 설정 파일 파싱
├── Logger.h / Logger.cpp    # 파일 로깅
├── DBConnection.h / .cpp    # PostgreSQL 연결 관리
├── DashboardService.h / .cpp # 프로젝트 대시보드
├── OrderService.h / .cpp    # 발주 트랜잭션 처리
├── SupplierService.h / .cpp # 공급업체 분석
├── Config.txt               # DB 접속 정보 (gitignore)
├── 최종 ERD.png              # ER 다이어그램
└── 최종 관계형 스키마.png      # 관계형 스키마
```

## Build & Run

```bash
# PostgreSQL libpq 필요
g++ -o scm_app main.cpp Config.cpp Logger.cpp DBConnection.cpp \
    DashboardService.cpp OrderService.cpp SupplierService.cpp -lpq

./scm_app
```

`Config.txt` 파일을 프로젝트 루트에 생성하세요:
```
host=localhost
port=5432
user=your_user
dbname=your_db
password=your_password
```

## Key SQL Techniques

- **Transaction**: `BEGIN` → multi-INSERT → `COMMIT` / `ROLLBACK`
- **Aggregation**: `SUM`, `COUNT`, `GROUP BY`, `HAVING`
- **Upsert**: `INSERT ... ON CONFLICT DO UPDATE`
- **Pagination**: `LIMIT` / `OFFSET`
- **Join**: `LEFT JOIN`, multi-table JOIN
