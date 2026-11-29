#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <list>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

class OrderedCache {
    std::size_t capacity;
    bool lru;
    std::list<std::uint64_t> order;
    std::unordered_map<std::uint64_t, std::list<std::uint64_t>::iterator> entries;

public:
    OrderedCache(std::size_t capacity, bool lru) : capacity(capacity), lru(lru) {}

    bool access(std::uint64_t key) {
        auto it = entries.find(key);
        if (it != entries.end()) {
            if (lru) order.splice(order.end(), order, it->second);
            return true;
        }
        if (capacity == 0) return false;
        if (entries.size() == capacity) {
            entries.erase(order.front());
            order.pop_front();
        }
        order.push_back(key);
        entries.emplace(key, std::prev(order.end()));
        return false;
    }
};

class LfuCache {
    struct Entry {
        std::size_t frequency;
        std::list<std::uint64_t>::iterator position;
    };
    std::size_t capacity;
    std::size_t minimum = 0;
    std::unordered_map<std::uint64_t, Entry> entries;
    std::unordered_map<std::size_t, std::list<std::uint64_t>> buckets;

public:
    explicit LfuCache(std::size_t capacity) : capacity(capacity) {}

    bool access(std::uint64_t key) {
        auto it = entries.find(key);
        if (it != entries.end()) {
            auto frequency = it->second.frequency;
            auto &old = buckets.at(frequency);
            old.erase(it->second.position);
            if (old.empty()) {
                buckets.erase(frequency);
                if (minimum == frequency) minimum++;
            }
            auto &next = buckets[frequency + 1];
            next.push_back(key);
            it->second = {frequency + 1, std::prev(next.end())};
            return true;
        }
        if (capacity == 0) return false;
        if (entries.size() == capacity) {
            auto &victims = buckets.at(minimum);
            entries.erase(victims.front());
            victims.pop_front();
            if (victims.empty()) buckets.erase(minimum);
        }
        minimum = 1;
        auto &bucket = buckets[1];
        bucket.push_back(key);
        entries.emplace(key, Entry{1, std::prev(bucket.end())});
        return false;
    }
};

template<class Cache>
void run(Cache &cache, const std::vector<std::uint64_t> &trace) {
    std::uint64_t hits = 0;
    const auto started = std::chrono::steady_clock::now();
    for (auto key : trace) hits += cache.access(key);
    const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now() - started).count();
    std::cout << "{\"requests\":" << trace.size() << ",\"hits\":" << hits
              << ",\"misses\":" << trace.size() - hits << ",\"elapsed_ns\":" << elapsed << "}\n";
}

int main(int argc, char **argv) {
    try {
        if (argc != 4) throw std::runtime_error("Usage: cache_scope fifo|lru|lfu capacity trace.txt");
        const std::string policy = argv[1], capacity_text = argv[2];
        if (capacity_text.empty() || capacity_text.find_first_not_of("0123456789") != std::string::npos)
            throw std::runtime_error("Capacity must be a nonnegative integer");
        const auto capacity = std::stoull(capacity_text);
        if (capacity > 10000000) throw std::runtime_error("Capacity exceeds experiment limit");
        std::ifstream file(argv[3]);
        if (!file) throw std::runtime_error("Cannot open trace");
        std::vector<std::uint64_t> trace;
        std::string token;
        while (file >> token) {
            if (token.find_first_not_of("0123456789") != std::string::npos)
                throw std::runtime_error("Trace must contain unsigned integer keys");
            trace.push_back(std::stoull(token));
        }
        if (!file.eof()) throw std::runtime_error("Trace read failed");
        if (policy == "lfu") {
            LfuCache cache(capacity);
            run(cache, trace);
        } else if (policy == "lru" || policy == "fifo") {
            OrderedCache cache(capacity, policy == "lru");
            run(cache, trace);
        } else throw std::runtime_error("Unknown policy");
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 2;
    }
}
