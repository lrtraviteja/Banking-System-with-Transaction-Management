#include "transaction.h"
#include <sstream>

std::string Transaction::to_line() const {
    // simple CSV: tx_id,timestamp,from,to,amount,status
    std::ostringstream oss;
    oss << tx_id << "," << timestamp << "," << from_account << "," << to_account << "," << amount << "," << status;
    return oss.str();
}

Transaction Transaction::from_line(const std::string &line) {
    Transaction t;
    std::istringstream iss(line);
    std::string token;
    
    if (!std::getline(iss, t.tx_id, ',')) return t;
    if (!std::getline(iss, t.timestamp, ',')) return t;
    if (!std::getline(iss, t.from_account, ',')) return t;
    if (!std::getline(iss, t.to_account, ',')) return t;
    if (!std::getline(iss, token, ',')) return t; t.amount = std::stoll(token);
    if (!std::getline(iss, t.status, ',')) {
        // last field may not have trailing comma
        // try to read rest
        std::getline(iss, t.status);
    }
    return t;
}
