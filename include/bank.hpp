#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <ctime>

struct Transaction {
    std::string id;           // uuid-like string
    std::string accountId;    // owning account
    std::time_t timestamp;    // epoch seconds
    std::string type;         // deposit, withdraw, transfer-in, transfer-out
    long long amountCents;    // positive integer cents
    std::string note;         // optional
};

struct Account {
    std::string id;           // uuid-like string
    std::string holderName;
    std::string kind;         // savings/current
    long long balanceCents;   // non-negative
    bool closed{false};
};

class BankStore {
public:
    virtual ~BankStore() = default;
    virtual bool load(std::unordered_map<std::string, Account>& accounts,
                      std::vector<Transaction>& txs) = 0;
    virtual bool save(const std::unordered_map<std::string, Account>& accounts,
                      const std::vector<Transaction>& txs) = 0;
};

class CsvBankStore : public BankStore {
public:
    explicit CsvBankStore(const std::string& dirPath);
    bool load(std::unordered_map<std::string, Account>& accounts,
              std::vector<Transaction>& txs) override;
    bool save(const std::unordered_map<std::string, Account>& accounts,
              const std::vector<Transaction>& txs) override;
private:
    std::string dir;
};

class BankService {
public:
    explicit BankService(BankStore& store);

    // Account ops
    std::string createAccount(const std::string& holderName, const std::string& kind);
    bool closeAccount(const std::string& accountId);
    // Returns true and fills out if found; otherwise false
    bool getAccount(const std::string& accountId, Account& out) const;
    std::vector<Account> listAccounts(bool includeClosed=false) const;

    // Money ops (all return success)
    bool deposit(const std::string& accountId, long long amountCents, const std::string& note = "");
    bool withdraw(const std::string& accountId, long long amountCents, const std::string& note = "");
    bool transfer(const std::string& fromId, const std::string& toId, long long amountCents, const std::string& note = "");

    // History
    std::vector<Transaction> history(const std::string& accountId, size_t limit=50) const;

    // Persistence
    bool load();
    bool save();

private:
    BankStore& store;
    std::unordered_map<std::string, Account> accounts; // id -> account
    std::vector<Transaction> txs;

    static std::string makeId();
    static std::time_t now();
};
