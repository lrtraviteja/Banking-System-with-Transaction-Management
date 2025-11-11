#pragma once

#include "transaction.h"
#include <string>
#include <fstream>
#include <mutex>

class Logger {
public:
    explicit Logger(const std::string &path);
    ~Logger();

    void append(const Transaction &t);
    void flush();

private:
    std::string path_;
    std::ofstream ofs_;
    std::mutex mtx_;
};
