#pragma once 

#include <atomic>
#include <string>
#include <chrono>
#include <random>

inline std::string generate_id() {
    static std::atomic<unsigned int> counter {0};
    static std::random_device rd;
    static std::mt19937 generator(rd());
    static std::uniform_int_distribution<int> letter(0, 25);

    unsigned int count = counter.fetch_add(1);
    auto timestamp = std::chrono::system_clock::now().time_since_epoch().count();

    std::string suffix;
    for (int i=0; i<3; ++i)
        suffix += static_cast<char>('A' + letter(generator));

    return std::to_string(count) + 
           "_" + 
           std::to_string(timestamp % 10000) + 
           "_" + 
           suffix;
}
