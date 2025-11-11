#include "bank.h"
#include <iostream>

int main() {
    std::cout << "Starting Banking App (C++)\n";
    Bank bank("data");

    while (true) {
        std::cout << "\nCommands:\n";
        std::cout << " 1) create <owner> <initial_balance>\n";
        std::cout << " 2) balance <account_id>\n";
        std::cout << " 3) transfer <from_id> <to_id> <amount>\n";
        std::cout << " 4) history\n";
        std::cout << " 5) save\n";
        std::cout << " 6) quit\n";
        std::cout << "> ";
        std::string cmd;
        if (!(std::cin >> cmd)) break;
        if (cmd == "create") {
            std::string owner; long long bal;
            std::cin >> owner >> bal;
            // Security validation: owner name must not be empty, balance must be non-negative
            if (owner.empty()) {
                std::cout << "Error: Owner name cannot be empty\n";
                std::string rest; std::getline(std::cin, rest);
                continue;
            }
            if (bal < 0) {
                std::cout << "Error: Initial balance cannot be negative\n";
                std::string rest; std::getline(std::cin, rest);
                continue;
            }
            auto id = bank.create_account(owner, bal);
            std::cout << "Created account " << id << " for " << owner << " with " << bal << "\n";
        } else if (cmd == "balance") {
            std::string id; std::cin >> id;
            // Security validation: account ID must not be empty
            if (id.empty()) {
                std::cout << "Error: Account ID cannot be empty\n";
                std::string rest; std::getline(std::cin, rest);
                continue;
            }
            try {
                auto bal = bank.get_balance(id);
                std::cout << "Balance(" << id << ") = " << bal << "\n";
            } catch (const std::exception &e) {
                std::cout << "Error: " << e.what() << "\n";
            }
        } else if (cmd == "transfer") {
            std::string a,b; long long amt; std::cin >> a >> b >> amt;
            // Security validation: account IDs must not be empty, amount must be positive
            if (a.empty() || b.empty()) {
                std::cout << "Error: Account IDs cannot be empty\n";
                std::string rest; std::getline(std::cin, rest);
                continue;
            }
            if (amt <= 0) {
                std::cout << "Error: Transfer amount must be positive\n";
                std::string rest; std::getline(std::cin, rest);
                continue;
            }
            std::string txid, reason;
            if (bank.transfer(a,b,amt,txid,reason)) {
                std::cout << "Transfer success, txid=" << txid << "\n";
            } else {
                std::cout << "Transfer failed: " << reason << "\n";
            }
        } else if (cmd == "history") {
            auto h = bank.get_history();
            for (const auto &t : h) {
                std::cout << t.tx_id << " " << t.timestamp << " " << t.from_account << "->" << t.to_account << " " << t.amount << " " << t.status << "\n";
            }
        } else if (cmd == "save") {
            try { bank.save_snapshot(); std::cout << "Saved snapshot\n"; } catch (...) { std::cout << "Save failed\n"; }
        } else if (cmd == "quit") {
            break;
        } else {
            std::cout << "Unknown command" << std::endl;
            // flush rest of line
            std::string rest; std::getline(std::cin, rest);
        }
    }

    std::cout << "Exiting." << std::endl;
    return 0;
}
