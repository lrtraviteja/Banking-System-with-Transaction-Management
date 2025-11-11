#pragma once

#include "account.h"
#include "transaction.h"
#include "logger.h"

#include <unordered_map>
#include <memory>
#include <string>
#include <vector>

class Bank {
public:
    explicit Bank(const std::string &data_dir = "data");

    std::string create_account(const std::string &owner, long long initial_balance = 0);
    long long get_balance(const std::string &account_id);
    bool transfer(const std::string &from_id, const std::string &to_id, long long amount, std::string &tx_id_out, std::string &reason);
    std::vector<Transaction> get_history() const;

    // persistence
    void save_snapshot() const;
    void load_snapshot();
    void replay_log();

private:
    std::unordered_map<std::string, std::shared_ptr<Account>> accounts_;
    std::vector<std::string> account_list_;
    std::unique_ptr<Logger> logger_;
    std::string data_dir_;

    std::string make_tx_id() const;
};
