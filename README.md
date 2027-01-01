Purchase Management System (C + MySQL)

A modular, console-based Purchase Management System developed in C and integrated with a MySQL relational database using the libmysql C API. Built in Visual Studio Code and compiled with GCC, the application connects directly to MySQL Workbench to manage products, record purchases, and maintain structured transaction records.
Features

Database Connectivity: Direct integration with MySQL Workbench via a dedicated db_connect.h module.
Modular Header Architecture: Clean separation of database connection logic (db_connect.h) and product operations (products.h) from the main source file (purchase_system.c / purchase_basic.c).
Product Management: Add, view, and manage product catalogs with pricing and stock details.
Purchase Recording: Log customer or vendor purchase transactions and automatically store them in MySQL.
Record Retrieval: View purchase history and product listings directly from the console.
Tech Stack

Language: C

Database: MySQL Server / MySQL Workbench
Connector: MySQL C API (mysql.h, libmysql.dll)
Compiler & IDE: GCC, Visual Studio Code

Database Setup
Run the following SQL script in MySQL Workbench before compiling the program:

CREATE DATABASE IF NOT EXISTS purchase_db;
USE purchase_db;

CREATE TABLE IF NOT EXISTS products (
    product_id INT AUTO_INCREMENT PRIMARY KEY,
    product_name VARCHAR(100) NOT NULL,
    price DECIMAL(10, 2) NOT NULL,
    stock INT NOT NULL DEFAULT 0
);

CREATE TABLE IF NOT EXISTS purchases (
    purchase_id INT AUTO_INCREMENT PRIMARY KEY,
    product_id INT NOT NULL,
    quantity INT NOT NULL,
    total_amount DECIMAL(10, 2) NOT NULL,
    purchase_date TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (product_id) REFERENCES products(product_id)
);


Update the MySQL host, username, password, and database name inside db_connect.h to match your local MySQL configuration.

Prerequisites

GCC Compiler (MinGW / MSYS2 on Windows)

MySQL Server & MySQL C Connector (include and lib folders)

libmysql.dll placed in the same directory as the compiled executable

Compilation & Execution

Compile the program using GCC by linking the MySQL include and library paths:

gcc purchase_system.c -o purchase_system.exe -I"C:/Program Files/MySQL/MySQL Server/include" -L"C:/Program Files/MySQL/MySQL Server/lib" -lmysql


Run the executable:

./purchase_system.exe


Project Structure

Purchase-Management-System-C-MySQL/
├── purchase_system.c    # Main C source file (or purchase_basic.c)
├── db_connect.h         # MySQL database connection header
├── products.h           # Product & purchase operations header
├── libmysql.dll         # MySQL runtime library (Windows)
└── README.md            # Project documentation


Usage

Ensure your MySQL Server is running and the database tables are created.

Launch the compiled executable from the terminal.

Use the console menu to manage products, record new purchases, and view saved database records.
