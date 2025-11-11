#include "bank.h"

#include <chrono>
#include <ctime>
#include <sstream>
#include <fstream>
#include <iomanip>
#include <algorithm>
#include <filesystem>

Bank::Bank(const std::string &data_dir) : data_dir_(data_dir) {
    // ensure data dir exists
    std::filesystem::create_directories(data_dir_);
    std::string log_path = data_dir_ + "/transactions.log";
    logger_ = std::make_unique<Logger>(log_path);
}

std::string Bank::make_tx_id() const {
    auto now = std::chrono::system_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
    std::ostringstream oss;
    oss << "tx-" << ms;
    return oss.str();
}

std::string Bank::create_account(const std::string &owner, long long initial_balance) {
    // generate simple account id
    static long long counter = 1000;
    std::ostringstream oss;
    oss << "A" << (counter++);
    std::string id = oss.str();
    auto acct = std::make_shared<Account>(id, owner, initial_balance);
    {
        accounts_.emplace(id, acct);
        account_list_.push_back(id);
    }
    // log creation as a transaction with from/to empty
    Transaction t;
    t.tx_id = make_tx_id();
    t.timestamp = "CREATED";
    t.from_account = "";
    t.to_account = id;
    t.amount = initial_balance;
    t.status = "SUCCESS";
    logger_->append(t);
    acct->history.push_back(t.to_line());

    return id;
}

long long Bank::get_balance(const std::string &account_id) {
    auto it = accounts_.find(account_id);
    if (it == accounts_.end()) throw std::runtime_error("Account not found");
    return it->second->balance;
}

bool Bank::transfer(const std::string &from_id, const std::string &to_id, long long amount, std::string &tx_id_out, std::string &reason) {
    if (amount <= 0) { reason = "Amount must be positive"; return false; }
    auto itf = accounts_.find(from_id);
    auto itt = accounts_.find(to_id);
    if (itf == accounts_.end() || itt == accounts_.end()) { reason = "Account not found"; return false; }
    auto a = itf->second;
    auto b = itt->second;
    // lock ordering by pointer address to avoid deadlock
    std::scoped_lock lock(a->mtx, b->mtx);
    if (a->balance < amount) { reason = "Insufficient funds"; 
        // log failed transaction
        Transaction tf;
        tf.tx_id = make_tx_id();
        tf.timestamp = "FAILED";
        tf.from_account = from_id;
        tf.to_account = to_id;
        tf.amount = amount;
        tf.status = "FAILED:INSUFFICIENT_FUNDS";
        logger_->append(tf);
        a->history.push_back(tf.to_line());
        return false; }

    a->balance -= amount;
    b->balance += amount;

    Transaction t;
    t.tx_id = make_tx_id();
    // ISO-like timestamp
    auto now = std::chrono::system_clock::now();
    std::time_t tt = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &tt);
#else
    localtime_r(&tt, &tm);
#endif
    std::ostringstream timeoss;
    timeoss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    t.timestamp = timeoss.str();
    t.from_account = from_id;
    t.to_account = to_id;
    t.amount = amount;
    t.status = "SUCCESS";

    logger_->append(t);
    a->history.push_back(t.to_line());
    b->history.push_back(t.to_line());
    tx_id_out = t.tx_id;
    return true;
}

std::vector<Transaction> Bank::get_history() const {
    std::vector<Transaction> out;
    std::ifstream ifs(data_dir_ + "/transactions.log");
    if (!ifs) return out;
    std::string line;
    while (std::getline(ifs, line)) {
        if (line.empty()) continue;
        out.push_back(Transaction::from_line(line));
    }
    return out;
}

void Bank::save_snapshot() const {
    std::ofstream ofs(data_dir_ + "/snapshot.dat");
    if (!ofs) throw std::runtime_error("Failed to write snapshot");
    for (const auto &id : account_list_) {
        auto it = accounts_.find(id);
        if (it == accounts_.end()) continue;
        const auto &acct = it->second;
        ofs << acct->id << "," << acct->owner << "," << acct->balance << "\n";
    }
    ofs.flush();
}

void Bank::load_snapshot() {
    std::ifstream ifs(data_dir_ + "/snapshot.dat");
    if (!ifs) return;
    std::string line;
    while (std::getline(ifs, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        std::string id, owner, bal;
        std::getline(iss, id, ',');
        std::getline(iss, owner, ',');
        std::getline(iss, bal, ',');
        long long b = std::stoll(bal);
        auto acct = std::make_shared<Account>(id, owner, b);
        accounts_.emplace(id, acct);
        account_list_.push_back(id);
    }
}

void Bank::replay_log() {
    // naive replay: read transactions and apply to accounts if not present
    std::ifstream ifs(data_dir_ + "/transactions.log");
    if (!ifs) return;
    std::string line;
    while (std::getline(ifs, line)) {
        if (line.empty()) continue;
        auto t = Transaction::from_line(line);
        if (t.to_account.empty() && t.from_account.empty()) continue;
        if (!t.from_account.empty() && t.to_account.empty()) continue;
        // ensure accounts exist
        if (!t.from_account.empty()) {
            if (accounts_.find(t.from_account) == accounts_.end()) {
                accounts_.emplace(t.from_account, std::make_shared<Account>(t.from_account, "unknown", 0));
                account_list_.push_back(t.from_account);
            }
        }
        if (!t.to_account.empty()) {
            if (accounts_.find(t.to_account) == accounts_.end()) {
                accounts_.emplace(t.to_account, std::make_shared<Account>(t.to_account, "unknown", 0));
                account_list_.push_back(t.to_account);
            }
        }
        // apply
        if (t.status.rfind("SUCCESS", 0) == 0) {
            if (!t.from_account.empty()) accounts_[t.from_account]->balance -= t.amount;
            if (!t.to_account.empty()) accounts_[t.to_account]->balance += t.amount;
        }
    }
}
