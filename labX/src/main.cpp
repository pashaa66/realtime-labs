#include <Windows.h>
#include <Psapi.h>

#include <atomic>
#include <cmath>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>
#include <thread>
#include <vector>

struct Position {
    double x;
    double y;
};

template<typename T>
struct Node {
    T data;
    Node<T>* next;
    std::uint64_t version;
};

class LockFreeVersionedStack {
public:
    using NodePtr = Node<Position>*;
    using AtomicNodePtr = std::atomic<NodePtr>;
    using AtomicVersion = std::atomic_uint;

    explicit LockFreeVersionedStack(std::size_t readers_num) : subs_num_(readers_num) {
        subscribers_ = new AtomicVersion[readers_num];
        for (std::size_t i = 0; i < readers_num; ++i) {
            subscribers_[i].store(0);
        }
    }

    ~LockFreeVersionedStack() {
        while (pop()) {
        }
        for (NodePtr node : trash_) {
            delete node;
        }
        delete[] subscribers_;
    }

    void push(Position value) {
        NodePtr new_node = new Node<Position>;
        new_node->data = value;
        new_node->next = stack_.head.load();
        new_node->version = stack_.version.load() + 1;
        stack_.head.store(new_node);
        ++stack_.version;
    }

    bool pop() {
        NodePtr old_node = stack_.head.load();
        if (old_node == nullptr) {
            return false;
        }

        NodePtr new_first_node = old_node->next;
        if (new_first_node != nullptr) {
            new_first_node->version = stack_.version.load() + 1;
        }
        stack_.head.store(new_first_node);
        ++stack_.version;
        update_trash(old_node);
        return true;
    }

    bool subscribe(unsigned int id, NodePtr& stack_ptr) {
        AtomicVersion& sub = subscribers_[id];
        while (sub.load(std::memory_order_relaxed) == stack_.version.load(std::memory_order_relaxed)) {
            if (stop_flag_.load()) {
                return false;
            }
        }

        unsigned int readed_version = sub.load();
        while (!sub.compare_exchange_strong(readed_version, stack_.version.load())) {
            if (stop_flag_.load()) {
                return false;
            }
        }
        stack_ptr = stack_.head.load();
        return true;
    }

    void unsubscribe(unsigned int id) {
        subscribers_[id].store(0);
    }

    void stop() {
        stop_flag_.store(true);
    }

    unsigned int last_version() const {
        return stack_.version.load();
    }

private:
    void update_trash(NodePtr old_node) {
        trash_.push_back(old_node);
        std::uint64_t min_version = (std::numeric_limits<std::uint64_t>::max)();
        for (std::size_t i = 0; i < subs_num_; ++i) {
            unsigned int version = subscribers_[i].load();
            if (version != 0 && version < min_version) {
                min_version = version;
            }
        }

        for (std::size_t i = 0; i < trash_.size();) {
            if (trash_[i]->version < min_version) {
                delete trash_[i];
                trash_.erase(trash_.begin() + i);
            } else {
                ++i;
            }
        }
    }

    struct VersionedHead {
        AtomicVersion version{0};
        AtomicNodePtr head{nullptr};
    };

    VersionedHead stack_;
    AtomicVersion* subscribers_;
    std::size_t subs_num_;
    std::vector<NodePtr> trash_;
    std::atomic_bool stop_flag_{false};
};

constexpr std::size_t readers_num = 4;
constexpr unsigned int point_count = 1000;
constexpr double step = 4.0 / point_count;
constexpr double epsilon = 1e-9;
constexpr unsigned int experiment_seconds = 30;

struct ReaderResult {
    std::uint64_t versions = 0;
    std::uint64_t checks = 0;
    std::uint64_t violations = 0;
};

bool check_snapshot(LockFreeVersionedStack::NodePtr node) {
    if (node == nullptr) {
        return true;
    }

    for (auto current = node; current != nullptr; current = current->next) {
        const Position& point = current->data;
        if (!std::isfinite(point.x) || !std::isfinite(point.y)) {
            return false;
        }
        if (point.x < -epsilon || point.x > 4.0 + epsilon) {
            return false;
        }
        double point_index = point.x / step;
        if (std::abs(point_index - std::round(point_index)) * step > epsilon) {
            return false;
        }
        double expected_y = -point.x * point.x + 4.0 * point.x;
        if (std::abs(point.y - expected_y) > epsilon) {
            return false;
        }
        if (current->next != nullptr && std::abs((point.x - current->next->data.x) - step) > epsilon) {
            return false;
        }
    }
    return true;
}

int main() {
    LockFreeVersionedStack stack(readers_num);
    std::atomic_bool finished{false};
    std::vector<ReaderResult> results(readers_num);
    std::uint64_t writer_versions = 0;

    std::thread writer([&]() {
        std::mt19937 generator(20261218);
        std::uniform_int_distribution<unsigned int> batch_distribution(1, 8);
        unsigned int next_index = 0;
        bool adding = true;
        while (!finished.load()) {
            unsigned int batch_size = batch_distribution(generator);
            if (adding) {
                for (unsigned int i = 0; i < batch_size && !finished.load(); ++i) {
                    if (next_index > point_count) {
                        adding = false;
                        break;
                    }
                    double x = 4.0 * next_index / point_count;
                    stack.push({x, -x * x + 4.0 * x});
                    ++writer_versions;
                    ++next_index;
                }
                if (next_index > point_count) {
                    adding = false;
                }
            } else {
                bool empty = false;
                for (unsigned int i = 0; i < batch_size && !finished.load(); ++i) {
                    if (stack.pop()) {
                        ++writer_versions;
                        if (next_index > 0) {
                            --next_index;
                        }
                    } else {
                        empty = true;
                        break;
                    }
                }
                if (empty) {
                    next_index = 0;
                }
                adding = true;
            }
        }
    });

    std::vector<std::thread> readers;
    for (unsigned int id = 0; id < readers_num; ++id) {
        readers.emplace_back([&, id]() {
            while (!finished.load()) {
                LockFreeVersionedStack::NodePtr snapshot = nullptr;
                if (stack.subscribe(id, snapshot)) {
                    ++results[id].versions;
                    ++results[id].checks;
                    if (!check_snapshot(snapshot)) {
                        ++results[id].violations;
                    }
                    stack.unsubscribe(id);
                }
            }
            stack.unsubscribe(id);
        });
    }

    std::thread memory_monitor([&]() {
        PROCESS_MEMORY_COUNTERS counters{};
        counters.cb = sizeof(counters);
        for (unsigned int second = 1; second <= experiment_seconds; ++second) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            if (GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters))) {
                std::cout << "Память, секунда " << second << ": "
                          << counters.WorkingSetSize / (1024 * 1024) << " МБ\n";
            }
        }
    });

    std::this_thread::sleep_for(std::chrono::seconds(experiment_seconds));
    finished.store(true);
    stack.stop();
    writer.join();
    for (std::thread& reader : readers) {
        reader.join();
    }
    memory_monitor.join();

    std::uint64_t total_checks = 0;
    std::uint64_t total_violations = 0;
    std::cout << "Seed: 20261218\n";
    std::cout << "Версий писателя: " << writer_versions << "\n";
    for (std::size_t i = 0; i < readers_num; ++i) {
        std::cout << "Читатель " << i + 1 << ": прочитано версий " << results[i].versions
                  << ", проверок прошло " << results[i].checks - results[i].violations
                  << ", нарушений " << results[i].violations << "\n";
        total_checks += results[i].checks;
        total_violations += results[i].violations;
    }
    std::cout << "Всего проверок прошло: " << total_checks - total_violations << "\n";
    std::cout << "Всего нарушений: " << total_violations << "\n";
    return 0;
}
