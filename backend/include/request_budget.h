#pragma once

#include <algorithm>
#include <chrono>
#include <mutex>

class RequestBudget {
   public:
    explicit RequestBudget(double rate) : rate_(rate), tokens_(rate * 2) {}

    bool Take(std::chrono::steady_clock::time_point now =
                  std::chrono::steady_clock::now()) {
        std::lock_guard<std::mutex> lock(mutex_);
        now = std::max(now, last_);
        const std::chrono::duration<double> elapsed = now - last_;
        last_ = now;
        tokens_ = std::min(rate_ * 2, tokens_ + elapsed.count() * rate_);
        if (tokens_ < 1) {
            return false;
        }
        tokens_ -= 1;
        return true;
    }

   private:
    std::mutex mutex_;
    const double rate_;
    double tokens_;
    std::chrono::steady_clock::time_point last_ =
        std::chrono::steady_clock::now();
};
