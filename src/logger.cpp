#include "logger.h"
#include <chrono>
#include <iostream>

Logger::Logger(const std::string &path) : path_(path) {
    ofs_.open(path_, std::ios::app | std::ios::out);
    if (!ofs_) {
        throw std::runtime_error("Failed to open log file: " + path_);
    }
}

Logger::~Logger() {
    flush();
    if (ofs_.is_open()) ofs_.close();
}

void Logger::append(const Transaction &t) {
    std::lock_guard<std::mutex> lg(mtx_);
    ofs_ << t.to_line() << "\n";
    ofs_.flush();
}

void Logger::flush() {
    std::lock_guard<std::mutex> lg(mtx_);
    if (ofs_) ofs_.flush();
}
