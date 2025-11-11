#pragma once

#include <string>
#include <vector>
#include <mutex>

struct Account {
    std::string id;
    std::string owner;
    long long balance{0};
    std::mutex mtx; // per-account lock
    std::vector<std::string> history;

    Account() = default;
    Account(std::string id_, std::string owner_, long long balance_ = 0)
        : id(std::move(id_)), owner(std::move(owner_)), balance(balance_) {}
};
