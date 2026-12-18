/*
 * CodeAlpha C++ Programming Internship - Task 4: Banking System
 *
 * Features
 *   - Customer, Account and Transaction classes
 *   - Create customers, open accounts (Savings / Current)
 *   - Deposits, withdrawals and fund transfers between accounts
 *   - Full transaction history per account, with "recent transactions" view
 *   - Account information display (owner, type, balance)
 *   - Data persisted to bank_data.txt, so nothing is lost between runs
 *
 * Design notes
 *   - Money is stored as integer cents (long long) so there are no
 *     floating-point rounding errors.
 *   - Withdrawals and transfers that would overdraw an account are rejected.
 *   - Every transaction gets a unique ID and a timestamp.
 *
 * Build:  g++ -std=c++17 -Wall -Wextra -O2 main.cpp -o bank
 */

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using Money = long long;  // every amount is stored in cents

constexpr const char* CURRENCY = "$";
constexpr Money MAX_AMOUNT = 100000000000LL;  // 1,000,000,000.00 per operation
constexpr Money MAX_BALANCE = std::numeric_limits<Money>::max();
const std::string DATA_FILE = "bank_data.txt";

// ============================================================================
//  Small helpers
// ============================================================================

std::string formatMoney(Money cents) {
    std::ostringstream os;
    if (cents < 0) {
        os << '-';
        cents = -cents;
    }
    os << CURRENCY << cents / 100 << '.' << std::setw(2) << std::setfill('0') << cents % 100;
    return os.str();
}

std::string formatTime(std::time_t t) {
    std::tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &tmv);
    return buf;
}

std::string trim(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

std::vector<std::string> split(const std::string& s, char delim) {
    std::vector<std::string> out;
    std::string item;
    std::istringstream ss(s);
    while (std::getline(ss, item, delim)) out.push_back(item);
    if (!s.empty() && s.back() == delim) out.push_back("");
    return out;
}

// The data file uses '|' as a separator, so keep it out of user-entered text.
std::string sanitize(std::string s) {
    for (char& c : s)
        if (c == '|' || c == '\n' || c == '\r') c = ' ';
    return s;
}

// ============================================================================
//  Transaction
// ============================================================================

enum class TxnType { Deposit = 0, Withdrawal = 1, TransferIn = 2, TransferOut = 3 };

const char* typeName(TxnType t) {
    switch (t) {
        case TxnType::Deposit:     return "Deposit";
        case TxnType::Withdrawal:  return "Withdrawal";
        case TxnType::TransferIn:  return "Transfer In";
        case TxnType::TransferOut: return "Transfer Out";
    }
    return "Unknown";
}

class Transaction {
public:
    Transaction(int id, TxnType type, Money amount, std::time_t when,
                Money balanceAfter, int counterparty)
        : id_(id), type_(type), amount_(amount), when_(when),
          balanceAfter_(balanceAfter), counterparty_(counterparty) {}

    int id() const { return id_; }
    TxnType type() const { return type_; }
    Money amount() const { return amount_; }
    std::time_t when() const { return when_; }
    Money balanceAfter() const { return balanceAfter_; }
    int counterparty() const { return counterparty_; }

    bool isCredit() const {
        return type_ == TxnType::Deposit || type_ == TxnType::TransferIn;
    }

    std::string details() const {
        if (type_ == TxnType::TransferIn)  return "from acc #" + std::to_string(counterparty_);
        if (type_ == TxnType::TransferOut) return "to acc #" + std::to_string(counterparty_);
        return "-";
    }

private:
    int id_;
    TxnType type_;
    Money amount_;
    std::time_t when_;
    Money balanceAfter_;
    int counterparty_;  // other account in a transfer, 0 otherwise
};

// ============================================================================
//  Account
// ============================================================================

enum class AccountType { Savings = 0, Current = 1 };

const char* accountTypeName(AccountType t) {
    return t == AccountType::Savings ? "Savings" : "Current";
}

class Account {
public:
    Account(int number, int ownerId, AccountType type, Money balance = 0)
        : number_(number), ownerId_(ownerId), type_(type), balance_(balance) {}

    int number() const { return number_; }
    int ownerId() const { return ownerId_; }
    AccountType type() const { return type_; }
    Money balance() const { return balance_; }
    const std::vector<Transaction>& history() const { return history_; }

    bool canCredit(Money amount) const {
        return amount > 0 && amount <= MAX_AMOUNT && balance_ <= MAX_BALANCE - amount;
    }
    bool canDebit(Money amount) const {
        return amount > 0 && amount <= balance_;
    }

    bool credit(Money amount, int txnId, TxnType type = TxnType::Deposit, int counterparty = 0) {
        if (!canCredit(amount)) return false;
        balance_ += amount;
        history_.emplace_back(txnId, type, amount, std::time(nullptr), balance_, counterparty);
        return true;
    }

    bool debit(Money amount, int txnId, TxnType type = TxnType::Withdrawal, int counterparty = 0) {
        if (!canDebit(amount)) return false;
        balance_ -= amount;
        history_.emplace_back(txnId, type, amount, std::time(nullptr), balance_, counterparty);
        return true;
    }

    // Used when loading from disk: re-adds a past transaction without touching the balance.
    void restore(const Transaction& t) { history_.push_back(t); }

private:
    int number_;
    int ownerId_;
    AccountType type_;
    Money balance_;
    std::vector<Transaction> history_;
};

// ============================================================================
//  Customer
// ============================================================================

class Customer {
public:
    Customer(int id, std::string name, std::string phone)
        : id_(id), name_(std::move(name)), phone_(std::move(phone)) {}

    int id() const { return id_; }
    const std::string& name() const { return name_; }
    const std::string& phone() const { return phone_; }
    const std::vector<int>& accountNumbers() const { return accounts_; }
    void addAccount(int accountNumber) { accounts_.push_back(accountNumber); }

private:
    int id_;
    std::string name_;
    std::string phone_;
    std::vector<int> accounts_;
};

// ============================================================================
//  Bank - owns customers/accounts and performs every operation
// ============================================================================

enum class LoadResult { Ok, NoFile, Corrupt };

class Bank {
public:
    int createCustomer(const std::string& name, const std::string& phone) {
        int id = nextCustomerId_++;
        customers_.emplace(id, Customer(id, sanitize(name), sanitize(phone)));
        return id;
    }

    // Returns the new account number, or 0 on failure (error text in err).
    int openAccount(int customerId, AccountType type, Money initialDeposit, std::string& err) {
        auto it = customers_.find(customerId);
        if (it == customers_.end()) {
            err = "Customer not found.";
            return 0;
        }
        if (initialDeposit < 0 || initialDeposit > MAX_AMOUNT) {
            err = "Invalid initial deposit.";
            return 0;
        }
        int number = nextAccountNo_++;
        accounts_.emplace(number, Account(number, customerId, type));
        it->second.addAccount(number);
        if (initialDeposit > 0) accounts_.at(number).credit(initialDeposit, nextTxnId_++);
        return number;
    }

    Customer* findCustomer(int id) {
        auto it = customers_.find(id);
        return it == customers_.end() ? nullptr : &it->second;
    }
    Account* findAccount(int number) {
        auto it = accounts_.find(number);
        return it == accounts_.end() ? nullptr : &it->second;
    }

    bool deposit(int accNo, Money amount, std::string& err) {
        Account* acc = findAccount(accNo);
        if (!acc) { err = "Account not found."; return false; }
        if (amount <= 0) { err = "Amount must be greater than zero."; return false; }
        if (!acc->canCredit(amount)) { err = "Deposit exceeds the allowed limit."; return false; }
        acc->credit(amount, nextTxnId_++);
        return true;
    }

    bool withdraw(int accNo, Money amount, std::string& err) {
        Account* acc = findAccount(accNo);
        if (!acc) { err = "Account not found."; return false; }
        if (amount <= 0) { err = "Amount must be greater than zero."; return false; }
        if (!acc->canDebit(amount)) {
            err = "Insufficient funds. Available balance: " + formatMoney(acc->balance());
            return false;
        }
        acc->debit(amount, nextTxnId_++);
        return true;
    }

    bool transfer(int fromNo, int toNo, Money amount, std::string& err) {
        Account* from = findAccount(fromNo);
        Account* to = findAccount(toNo);
        if (!from) { err = "Source account not found."; return false; }
        if (!to) { err = "Destination account not found."; return false; }
        if (fromNo == toNo) { err = "Cannot transfer to the same account."; return false; }
        if (amount <= 0) { err = "Amount must be greater than zero."; return false; }
        if (!from->canDebit(amount)) {
            err = "Insufficient funds. Available balance: " + formatMoney(from->balance());
            return false;
        }
        if (!to->canCredit(amount)) { err = "Destination account cannot accept this amount."; return false; }
        // Both checks passed, so both steps below are guaranteed to succeed.
        from->debit(amount, nextTxnId_++, TxnType::TransferOut, toNo);
        to->credit(amount, nextTxnId_++, TxnType::TransferIn, fromNo);
        return true;
    }

    const std::map<int, Customer>& customers() const { return customers_; }

    // ---- Persistence -------------------------------------------------------
    //  NEXT|nextCustomerId|nextAccountNo|nextTxnId
    //  C|id|name|phone
    //  A|number|ownerId|type|balanceCents
    //  T|accNo|txnId|type|amountCents|timestamp|balanceAfterCents|counterparty

    bool save(const std::string& path) const {
        std::ofstream out(path, std::ios::trunc);
        if (!out) return false;
        out << "NEXT|" << nextCustomerId_ << '|' << nextAccountNo_ << '|' << nextTxnId_ << '\n';
        for (const auto& [id, c] : customers_)
            out << "C|" << id << '|' << sanitize(c.name()) << '|' << sanitize(c.phone()) << '\n';
        for (const auto& [no, a] : accounts_)
            out << "A|" << no << '|' << a.ownerId() << '|' << static_cast<int>(a.type())
                << '|' << a.balance() << '\n';
        for (const auto& [no, a] : accounts_)
            for (const auto& t : a.history())
                out << "T|" << no << '|' << t.id() << '|' << static_cast<int>(t.type()) << '|'
                    << t.amount() << '|' << static_cast<long long>(t.when()) << '|'
                    << t.balanceAfter() << '|' << t.counterparty() << '\n';
        return static_cast<bool>(out);
    }

    LoadResult load(const std::string& path) {
        std::ifstream in(path);
        if (!in) return LoadResult::NoFile;
        try {
            std::string line;
            while (std::getline(in, line)) {
                if (line.empty()) continue;
                auto f = split(line, '|');
                if (f[0] == "NEXT" && f.size() == 4) {
                    nextCustomerId_ = std::stoi(f[1]);
                    nextAccountNo_ = std::stoi(f[2]);
                    nextTxnId_ = std::stoi(f[3]);
                } else if (f[0] == "C" && f.size() == 4) {
                    int id = std::stoi(f[1]);
                    customers_.emplace(id, Customer(id, f[2], f[3]));
                } else if (f[0] == "A" && f.size() == 5) {
                    int no = std::stoi(f[1]);
                    int owner = std::stoi(f[2]);
                    int type = std::stoi(f[3]);
                    if (type != 0 && type != 1) throw std::runtime_error("bad account type");
                    accounts_.emplace(no, Account(no, owner, static_cast<AccountType>(type),
                                                  std::stoll(f[4])));
                    auto c = customers_.find(owner);
                    if (c != customers_.end()) c->second.addAccount(no);
                } else if (f[0] == "T" && f.size() == 8) {
                    auto a = accounts_.find(std::stoi(f[1]));
                    int type = std::stoi(f[3]);
                    if (type < 0 || type > 3) throw std::runtime_error("bad txn type");
                    if (a != accounts_.end())
                        a->second.restore(Transaction(std::stoi(f[2]), static_cast<TxnType>(type),
                                                      std::stoll(f[4]),
                                                      static_cast<std::time_t>(std::stoll(f[5])),
                                                      std::stoll(f[6]), std::stoi(f[7])));
                } else {
                    throw std::runtime_error("unrecognised line");
                }
            }
        } catch (const std::exception&) {
            customers_.clear();
            accounts_.clear();
            return LoadResult::Corrupt;
        }
        return LoadResult::Ok;
    }

private:
    std::map<int, Customer> customers_;
    std::map<int, Account> accounts_;
    int nextCustomerId_ = 1001;
    int nextAccountNo_ = 100001;
    int nextTxnId_ = 1;
};

// ============================================================================
//  Console input helpers (every prompt re-asks until the input is valid)
// ============================================================================

struct InputClosed {};  // thrown when stdin ends (Ctrl+D / Ctrl+Z)

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string s;
    if (!std::getline(std::cin, s)) throw InputClosed{};
    return trim(s);
}

int readInt(const std::string& prompt, int lo, int hi, std::optional<int> def = std::nullopt) {
    while (true) {
        std::string s = readLine(prompt);
        if (s.empty() && def) return *def;
        try {
            size_t pos = 0;
            long long v = std::stoll(s, &pos);
            if (pos == s.size() && v >= lo && v <= hi) return static_cast<int>(v);
        } catch (const std::exception&) {
        }
        std::cout << "  Please enter a whole number between " << lo << " and " << hi << ".\n";
    }
}

int readId(const std::string& prompt) {
    return readInt(prompt, 1, std::numeric_limits<int>::max());
}

bool allDigits(const std::string& s) {
    return std::all_of(s.begin(), s.end(), [](unsigned char c) { return std::isdigit(c); });
}

// Parses "250", "250.5" or "250.75" into cents. Rejects anything else.
bool parseMoney(const std::string& s, Money& out) {
    if (s.empty()) return false;
    size_t dot = s.find('.');
    std::string whole = s.substr(0, dot);
    std::string frac = (dot == std::string::npos) ? "" : s.substr(dot + 1);
    if (whole.empty() && frac.empty()) return false;
    if (!allDigits(whole) || !allDigits(frac) || frac.size() > 2 || whole.size() > 10) return false;
    while (frac.size() < 2) frac += '0';
    out = (whole.empty() ? 0 : std::stoll(whole)) * 100 + std::stoll(frac);
    return true;
}

Money readMoney(const std::string& prompt, bool allowZero = false) {
    while (true) {
        std::string s = readLine(prompt);
        if (s.empty() && allowZero) return 0;
        Money m = 0;
        if (parseMoney(s, m) && m <= MAX_AMOUNT && (m > 0 || allowZero)) return m;
        std::cout << "  Enter a positive amount with at most 2 decimals (e.g. 250.75).\n";
    }
}

std::string readName(const std::string& prompt) {
    while (true) {
        std::string s = readLine(prompt);
        if (!s.empty() && s.size() <= 50) return s;
        std::cout << "  Name must be 1-50 characters.\n";
    }
}

std::string readPhone(const std::string& prompt) {
    while (true) {
        std::string s = readLine(prompt);
        bool ok = s.size() >= 7 && s.size() <= 20 &&
                  std::all_of(s.begin(), s.end(), [](unsigned char c) {
                      return std::isdigit(c) || c == '+' || c == '-' || c == ' ';
                  });
        if (ok) return s;
        std::cout << "  Phone must be 7-20 characters: digits, spaces, '+' or '-'.\n";
    }
}

// ============================================================================
//  Display helpers
// ============================================================================

void printAccount(Bank& bank, const Account& acc) {
    const Customer* owner = bank.findCustomer(acc.ownerId());
    std::cout << "\n  Account #" << acc.number() << " (" << accountTypeName(acc.type()) << ")\n"
              << "  Owner   : " << (owner ? owner->name() : "unknown")
              << " (customer ID " << acc.ownerId() << ")\n"
              << "  Balance : " << formatMoney(acc.balance()) << "\n"
              << "  Transactions on record: " << acc.history().size() << "\n";
}

void printTransactions(const Account& acc, size_t count) {
    const auto& h = acc.history();
    if (h.empty()) {
        std::cout << "  No transactions yet.\n";
        return;
    }
    size_t shown = std::min(count, h.size());
    std::cout << "\n  Last " << shown << " transaction(s) for account #" << acc.number()
              << " (newest first)\n  "
              << std::string(86, '-') << "\n  "
              << std::left << std::setfill(' ') << std::setw(6) << "ID" << std::setw(21) << "Date/Time"
              << std::setw(14) << "Type" << std::right << std::setw(16) << "Amount"
              << std::setw(16) << "Balance" << "  Details\n  " << std::string(86, '-') << "\n";
    for (size_t i = 0; i < shown; ++i) {
        const Transaction& t = h[h.size() - 1 - i];
        std::string amount = (t.isCredit() ? "+" : "-") + formatMoney(t.amount());
        std::cout << "  " << std::left << std::setfill(' ') << std::setw(6) << t.id()
                  << std::setw(21) << formatTime(t.when()) << std::setw(14) << typeName(t.type())
                  << std::right << std::setw(16) << amount << std::setw(16)
                  << formatMoney(t.balanceAfter()) << "  " << t.details() << "\n";
    }
    std::cout << std::left;
}

Account* askAccount(Bank& bank, const std::string& prompt) {
    Account* acc = bank.findAccount(readId(prompt));
    if (!acc) std::cout << "  Account not found.\n";
    return acc;
}

// ============================================================================
//  Menu actions
// ============================================================================

void createCustomerFlow(Bank& bank) {
    std::string name = readName("  Full name: ");
    std::string phone = readPhone("  Phone number: ");
    int id = bank.createCustomer(name, phone);
    std::cout << "  Customer created. Customer ID: " << id << "\n";
}

void openAccountFlow(Bank& bank) {
    int custId = readId("  Customer ID: ");
    if (!bank.findCustomer(custId)) {
        std::cout << "  Customer not found.\n";
        return;
    }
    int t = readInt("  Account type (1 = Savings, 2 = Current): ", 1, 2);
    Money initial = readMoney("  Initial deposit (press Enter for 0): ", true);
    std::string err;
    int no = bank.openAccount(custId, t == 1 ? AccountType::Savings : AccountType::Current,
                              initial, err);
    if (no == 0) std::cout << "  Error: " << err << "\n";
    else std::cout << "  Account opened. Account number: " << no << "\n";
}

void depositFlow(Bank& bank) {
    Account* acc = askAccount(bank, "  Account number: ");
    if (!acc) return;
    Money amount = readMoney("  Amount to deposit: ");
    std::string err;
    if (bank.deposit(acc->number(), amount, err))
        std::cout << "  Deposited " << formatMoney(amount) << ". New balance: "
                  << formatMoney(acc->balance()) << "\n";
    else
        std::cout << "  Error: " << err << "\n";
}

void withdrawFlow(Bank& bank) {
    Account* acc = askAccount(bank, "  Account number: ");
    if (!acc) return;
    Money amount = readMoney("  Amount to withdraw: ");
    std::string err;
    if (bank.withdraw(acc->number(), amount, err))
        std::cout << "  Withdrew " << formatMoney(amount) << ". New balance: "
                  << formatMoney(acc->balance()) << "\n";
    else
        std::cout << "  Error: " << err << "\n";
}

void transferFlow(Bank& bank) {
    Account* from = askAccount(bank, "  From account number: ");
    if (!from) return;
    Account* to = askAccount(bank, "  To account number: ");
    if (!to) return;
    Money amount = readMoney("  Amount to transfer: ");
    std::string err;
    if (bank.transfer(from->number(), to->number(), amount, err))
        std::cout << "  Transferred " << formatMoney(amount) << " from #" << from->number()
                  << " to #" << to->number() << ". New balance of #" << from->number() << ": "
                  << formatMoney(from->balance()) << "\n";
    else
        std::cout << "  Error: " << err << "\n";
}

void accountDetailsFlow(Bank& bank) {
    Account* acc = askAccount(bank, "  Account number: ");
    if (acc) printAccount(bank, *acc);
}

void recentTransactionsFlow(Bank& bank) {
    Account* acc = askAccount(bank, "  Account number: ");
    if (!acc) return;
    int n = readInt("  How many recent transactions? [5]: ", 1, 1000, 5);
    printTransactions(*acc, static_cast<size_t>(n));
}

void customerOverviewFlow(Bank& bank) {
    Customer* c = bank.findCustomer(readId("  Customer ID: "));
    if (!c) {
        std::cout << "  Customer not found.\n";
        return;
    }
    std::cout << "\n  Customer #" << c->id() << ": " << c->name() << "  |  Phone: " << c->phone() << "\n";
    if (c->accountNumbers().empty()) {
        std::cout << "  No accounts yet.\n";
        return;
    }
    Money total = 0;
    for (int no : c->accountNumbers()) {
        const Account* a = bank.findAccount(no);
        if (!a) continue;
        std::cout << "    Account #" << no << "  " << std::left << std::setw(8) << accountTypeName(a->type())
                  << std::right << std::setw(16) << formatMoney(a->balance()) << "\n";
        total += a->balance();
    }
    std::cout << std::left << "  Total across accounts: " << formatMoney(total) << "\n";
}

void printMenu() {
    std::cout << "\n=========== CodeAlpha Bank ===========\n"
                 "  1. Create customer\n"
                 "  2. Open account\n"
                 "  3. Deposit\n"
                 "  4. Withdraw\n"
                 "  5. Transfer funds\n"
                 "  6. Account details\n"
                 "  7. Recent transactions\n"
                 "  8. Customer overview\n"
                 "  0. Save and exit\n"
                 "======================================\n";
}

void runMenu(Bank& bank) {
    while (true) {
        printMenu();
        int choice = readInt("Choose an option: ", 0, 8);
        switch (choice) {
            case 1: createCustomerFlow(bank); break;
            case 2: openAccountFlow(bank); break;
            case 3: depositFlow(bank); break;
            case 4: withdrawFlow(bank); break;
            case 5: transferFlow(bank); break;
            case 6: accountDetailsFlow(bank); break;
            case 7: recentTransactionsFlow(bank); break;
            case 8: customerOverviewFlow(bank); break;
            case 0: return;
        }
        // Save after every action so an unexpected exit never loses data.
        if (!bank.save(DATA_FILE)) std::cout << "  Warning: could not save to " << DATA_FILE << ".\n";
    }
}

int main() {
    Bank bank;
    switch (bank.load(DATA_FILE)) {
        case LoadResult::Ok:
            std::cout << "Loaded existing data from " << DATA_FILE << ".\n";
            break;
        case LoadResult::NoFile:
            std::cout << "No saved data found - starting with an empty bank.\n";
            break;
        case LoadResult::Corrupt:
            std::cerr << DATA_FILE << " is corrupted. Fix or remove it and restart "
                                      "(nothing has been overwritten).\n";
            return 1;
    }

    try {
        runMenu(bank);
    } catch (const InputClosed&) {
        std::cout << "\nInput closed.\n";
    }

    if (!bank.save(DATA_FILE)) std::cerr << "Error: could not save to " << DATA_FILE << ".\n";
    std::cout << "Data saved. Goodbye!\n";
    return 0;
}
