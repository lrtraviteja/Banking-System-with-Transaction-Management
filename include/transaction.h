#pragma once

#include <string>

struct Transaction {
    std::string tx_id;
    std::string from_account;
    std::string to_account;
    long long amount{0};
    std::string timestamp; // human readable
    std::string status; // e.g., "SUCCESS" or "FAILED"

    std::string to_line() const;
    static Transaction from_line(const std::string &line);
};
