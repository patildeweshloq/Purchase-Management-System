#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mysql.h>

#define DB_HOST "localhost"
#define DB_USER "root"
#define DB_PASS "your_password"   // <-- Apna MySQL password yahan daalo
#define DB_NAME "purchase_management_db"
#define DB_PORT 3306

void clearInputBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

MYSQL* connectDatabase() {
    MYSQL *conn = mysql_init(NULL);
    if (conn == NULL) {
        fprintf(stderr, "mysql_init() failed.\n");
        exit(1);
    }

    if (mysql_real_connect(conn, DB_HOST, DB_USER, DB_PASS, DB_NAME, DB_PORT, NULL, 0) == NULL) {
        fprintf(stderr, "Database Connection Failed: %s\n", mysql_error(conn));
        mysql_close(conn);
        exit(1);
    }
    return conn;
}

void viewProducts(MYSQL *conn) {
    if (mysql_query(conn, "SELECT product_id, product_name, stock FROM products ORDER BY product_id")) {
        fprintf(stderr, "Query Error: %s\n", mysql_error(conn));
        return;
    }

    MYSQL_RES *res = mysql_store_result(conn);
    if (res == NULL) {
        fprintf(stderr, "Store Result Error: %s\n", mysql_error(conn));
        return;
    }

    MYSQL_ROW row;
    printf("\n==================== PRODUCTS & STOCK ====================\n");
    printf("%-6s | %-30s | %-10s\n", "ID", "Product Name", "Stock");
    printf("----------------------------------------------------------\n");

    int count = 0;
    while ((row = mysql_fetch_row(res))) {
        printf("%-6s | %-30s | %-10s\n", row[0], row[1], row[2]);
        count++;
    }
    if (count == 0) {
        printf("No products found.\n");
    }
    printf("==========================================================\n");
    mysql_free_result(res);
}

void viewSuppliers(MYSQL *conn) {
    if (mysql_query(conn, "SELECT supplier_id, supplier_name, contact FROM suppliers ORDER BY supplier_id")) {
        fprintf(stderr, "Query Error: %s\n", mysql_error(conn));
        return;
    }

    MYSQL_RES *res = mysql_store_result(conn);
    if (res == NULL) {
        fprintf(stderr, "Store Result Error: %s\n", mysql_error(conn));
        return;
    }

    MYSQL_ROW row;
    printf("\n======================= SUPPLIERS ========================\n");
    printf("%-6s | %-30s | %-15s\n", "ID", "Supplier Name", "Contact");
    printf("----------------------------------------------------------\n");

    int count = 0;
    while ((row = mysql_fetch_row(res))) {
        printf("%-6s | %-30s | %-15s\n", row[0], row[1], row[2] ? row[2] : "N/A");
        count++;
    }
    if (count == 0) {
        printf("No suppliers found.\n");
    }
    printf("==========================================================\n");
    mysql_free_result(res);
}

void addProduct(MYSQL *conn) {
    char name[100], escName[201], query[350];
    int initialStock = 0;

    printf("\nEnter Product Name: ");
    fgets(name, sizeof(name), stdin);
    name[strcspn(name, "\n")] = '\0';

    printf("Enter Initial Stock: ");
    if (scanf("%d", &initialStock) != 1 || initialStock < 0) {
        printf("Invalid stock value.\n");
        clearInputBuffer();
        return;
    }
    clearInputBuffer();

    mysql_real_escape_string(conn, escName, name, strlen(name));
    snprintf(query, sizeof(query),
             "INSERT INTO products (product_name, stock) VALUES ('%s', %d)",
             escName, initialStock);

    if (mysql_query(conn, query)) {
        fprintf(stderr, "Failed to add product: %s\n", mysql_error(conn));
    } else {
        printf("Product '%s' added successfully!\n", name);
    }
}

void addSupplier(MYSQL *conn) {
    char name[100], contact[20];
    char escName[201], escContact[41], query[400];

    printf("\nEnter Supplier Name: ");
    fgets(name, sizeof(name), stdin);
    name[strcspn(name, "\n")] = '\0';

    printf("Enter Contact Number: ");
    fgets(contact, sizeof(contact), stdin);
    contact[strcspn(contact, "\n")] = '\0';

    mysql_real_escape_string(conn, escName, name, strlen(name));
    mysql_real_escape_string(conn, escContact, contact, strlen(contact));
    snprintf(query, sizeof(query),
             "INSERT INTO suppliers (supplier_name, contact) VALUES ('%s', '%s')",
             escName, escContact);

    if (mysql_query(conn, query)) {
        fprintf(stderr, "Failed to add supplier: %s\n", mysql_error(conn));
    } else {
        printf("Supplier '%s' added successfully!\n", name);
    }
}

void recordPurchase(MYSQL *conn) {
    int productId, supplierId, quantity;
    double price, totalCost;
    char insertQuery[512], updateQuery[256];

    viewProducts(conn);
    viewSuppliers(conn);

    printf("\n--- Record New Purchase ---\n");
    printf("Enter Product ID: ");
    if (scanf("%d", &productId) != 1) {
        printf("Invalid Product ID.\n");
        clearInputBuffer();
        return;
    }

    printf("Enter Supplier ID: ");
    if (scanf("%d", &supplierId) != 1) {
        printf("Invalid Supplier ID.\n");
        clearInputBuffer();
        return;
    }

    printf("Enter Purchase Quantity: ");
    if (scanf("%d", &quantity) != 1 || quantity <= 0) {
        printf("Quantity must be greater than 0.\n");
        clearInputBuffer();
        return;
    }

    printf("Enter Unit Purchase Price: ");
    if (scanf("%lf", &price) != 1 || price < 0) {
        printf("Invalid purchase price.\n");
        clearInputBuffer();
        return;
    }
    clearInputBuffer();

    totalCost = quantity * price;

    // Transaction start so purchase record & stock update stay synced
    mysql_autocommit(conn, 0);

    snprintf(insertQuery, sizeof(insertQuery),
             "INSERT INTO purchases (product_id, supplier_id, quantity, purchase_price, total_cost) "
             "VALUES (%d, %d, %d, %.2f, %.2f)",
             productId, supplierId, quantity, price, totalCost);

    if (mysql_query(conn, insertQuery)) {
        fprintf(stderr, "Purchase Insert Failed (check Product/Supplier ID): %s\n", mysql_error(conn));
        mysql_rollback(conn);
        mysql_autocommit(conn, 1);
        return;
    }

    snprintf(updateQuery, sizeof(updateQuery),
             "UPDATE products SET stock = stock + %d WHERE product_id = %d",
             quantity, productId);

    if (mysql_query(conn, updateQuery)) {
        fprintf(stderr, "Stock Update Failed: %s\n", mysql_error(conn));
        mysql_rollback(conn);
        mysql_autocommit(conn, 1);
        return;
    }

    mysql_commit(conn);
    mysql_autocommit(conn, 1);

    printf("\nPurchase recorded successfully!\n");
    printf("Total Cost: %.2f | Stock increased by +%d units.\n", totalCost, quantity);
}

void viewPurchaseHistory(MYSQL *conn) {
    const char *query =
        "SELECT p.purchase_id, pr.product_name, s.supplier_name, "
        "p.quantity, p.purchase_price, p.total_cost, p.purchase_date "
        "FROM purchases p "
        "JOIN products pr ON p.product_id = pr.product_id "
        "JOIN suppliers s ON p.supplier_id = s.supplier_id "
        "ORDER BY p.purchase_id DESC";

    if (mysql_query(conn, query)) {
        fprintf(stderr, "Query Error: %s\n", mysql_error(conn));
        return;
    }

    MYSQL_RES *res = mysql_store_result(conn);
    if (res == NULL) {
        fprintf(stderr, "Store Result Error: %s\n", mysql_error(conn));
        return;
    }

    MYSQL_ROW row;
    printf("\n========================================= PURCHASE HISTORY =========================================\n");
    printf("%-4s | %-20s | %-22s | %-5s | %-9s | %-10s | %-19s\n",
           "ID", "Product", "Supplier", "Qty", "Price", "Total", "Date");
    printf("----------------------------------------------------------------------------------------------------\n");

    int count = 0;
    while ((row = mysql_fetch_row(res))) {
        printf("%-4s | %-20s | %-22s | %-5s | %-9s | %-10s | %-19s\n",
               row[0], row[1], row[2], row[3], row[4], row[5], row[6]);
        count++;
    }
    if (count == 0) {
        printf("No purchase records found.\n");
    }
    printf("====================================================================================================\n");
    mysql_free_result(res);
}

int main() {
    MYSQL *conn = connectDatabase();
    int choice;

    printf("Connected to MySQL (%s) successfully!\n", DB_NAME);

    while (1) {
        printf("\n========== PURCHASE MANAGEMENT SYSTEM ==========\n");
        printf("1. View Products & Stock\n");
        printf("2. View Suppliers\n");
        printf("3. Add New Product\n");
        printf("4. Add New Supplier\n");
        printf("5. Record Purchase (Auto-Update Stock)\n");
        printf("6. View Purchase History\n");
        printf("7. Exit\n");
        printf("================================================\n");
        printf("Enter your choice: ");

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input. Please enter a number (1-7).\n");
            clearInputBuffer();
            continue;
        }
        clearInputBuffer();

        switch (choice) {
            case 1: viewProducts(conn); break;
            case 2: viewSuppliers(conn); break;
            case 3: addProduct(conn); break;
            case 4: addSupplier(conn); break;
            case 5: recordPurchase(conn); break;
            case 6: viewPurchaseHistory(conn); break;
            case 7:
                mysql_close(conn);
                printf("Exiting Purchase Management System. Goodbye!\n");
                return 0;
            default:
                printf("Invalid choice! Select between 1 and 7.\n");
        }
    }
}
