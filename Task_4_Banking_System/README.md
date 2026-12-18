# CodeAlpha Bank – Banking Management System

## Project Overview

CodeAlpha Bank is a console-based Banking Management System developed using C++ as part of the CodeAlpha C++ Programming Internship.

The application allows users to create customers, open savings and current accounts, deposit money, withdraw funds, transfer money between accounts, and view transaction history. It also stores banking records in a text file to preserve data between program executions.

## Features

- Create and manage customer records.
- Open Savings and Current accounts.
- Generate unique customer IDs and account numbers.
- Deposit money into accounts.
- Withdraw money from accounts.
- Transfer funds between bank accounts.
- Check account balance and details.
- View recent transaction history.
- Display customer account overview.
- Automatically save banking data.
- Restore previously saved data when restarting.
- Validate user input and prevent invalid transactions.
- Prevent withdrawals and transfers exceeding available balance.

## Technologies Used

- Programming Language: C++
- Standard: C++17
- Object-Oriented Programming (OOP)
- Classes and Objects
- STL Maps and Vectors
- File Handling
- Input Validation
- Date and Time Handling

## Main Classes

### 1. Customer
Stores customer information, including customer ID, name, phone number, and associated account numbers.

### 2. Account
Manages account information, including account number, owner ID, account type, balance, deposits, and withdrawals.

### 3. Transaction
Stores transaction details, including transaction ID, type, amount, date, time, and balance after the transaction.

### 4. Bank
Manages customers and accounts and handles deposits, withdrawals, fund transfers, and data persistence.

## Banking Operations

| Operation | Description |
|---|---|
| Create Customer | Registers a new customer |
| Open Account | Creates a Savings or Current account |
| Deposit | Adds money to an account |
| Withdraw | Withdraws money from an account |
| Fund Transfer | Transfers money between accounts |
| Account Details | Displays account information |
| Recent Transactions | Shows recent account transactions |
| Customer Overview | Displays customer accounts and total balance |
| Save and Exit | Saves banking data and exits the application |

## Data Storage

The application uses file handling to store customer records, account information, balances, and transaction history.

**Data File:** `bank_data.txt`

Existing records are automatically loaded when the application starts. Banking data is saved after every menu operation and when the application exits.

## Money Handling

All monetary values are stored internally as integer cents to avoid floating-point rounding errors.

The application supports amounts with up to two decimal places.

## How to Run

### Requirements

- C++ compiler supporting C++17.
- Visual Studio Code or any compatible C++ IDE.

### Compilation

Compile the program using:

```bash
g++ -std=c++17 -Wall -Wextra -O2 main.cpp -o bank
```

### Run the Program

For Windows:

```bash
bank.exe
```

For Linux:

```bash
./bank
```

## Project Structure

```text
Task_4_Banking_System/
│
├── main.cpp
├── README.md
└── bank_data.txt
```

Note: `bank_data.txt` is automatically created when the application saves its data.

## Internship Details

**Organization:** CodeAlpha

**Program:** C++ Programming Internship

**Task:** Task 4 – Banking System

## Developer

**Sameet Sikandar**

GitHub: https://github.com/Sameet-2007

---

Developed as part of the CodeAlpha C++ Programming Internship.
