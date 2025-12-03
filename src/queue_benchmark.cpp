#include "boost_lockfree_queue.hpp"
#include "iqueue.hpp"
#include "mpmc_queue.hpp"
#include "mpsc_queue.hpp"
#include "mutex_queue.hpp"
#include "spmc_queue.hpp"
#include "spsc_ring.hpp"

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

struct Result
{
    std::string _pattern;
    int _threads;
    int _producers;
    int _consumers;
    uint64_t _total_msgs;
    double _mean_execution_time_in_seconds;
    double _operations_per_second;
};

struct TestConfig
{
    std::string _name;
    int _producers;
    int _consumers;
};

const uint64_t TOTAL_MESSAGES = 4'000'000; // Fixed total work.
const int ITERATIONS = 5;                  // 3 valid iterations (min/max discarded).

template <typename QueueT>
double run_template_fixed_total(int producers, int consumers)
{
    QueueT queue(1 << 16);
    std::atomic<uint64_t> produced{0};
    std::atomic<uint64_t> consumed{0};

    auto producer_fn = [&](uint64_t target)
    {
        for (uint64_t i = 0; i < target; i++)
        {
            while (!queue.push(1))
            {
            }

            produced.fetch_add(1, std::memory_order_relaxed);
        }
    };

    auto consumer_fn = [&](uint64_t target)
    {
        uint64_t got = 0;
        int v;

        while (got < target)
        {
            if (queue.pop(v))
                ++got;
        }

        consumed.fetch_add(got, std::memory_order_relaxed);
    };

    std::vector<std::thread> producer_threads;
    std::vector<std::thread> consumer_threads;

    uint64_t per_producer = TOTAL_MESSAGES / producers;
    uint64_t remainder_producer = TOTAL_MESSAGES % producers;

    for (int i = 0; i < producers; i++)
    {
        uint64_t target = per_producer + (i == 0 ? remainder_producer : 0);
        producer_threads.emplace_back(producer_fn, target);
    }

    uint64_t per_consumer = TOTAL_MESSAGES / consumers;
    uint64_t remainder_consumer = TOTAL_MESSAGES % consumers;

    for (int i = 0; i < consumers; i++)
    {
        uint64_t target = per_consumer + (i == 0 ? remainder_consumer : 0);
        consumer_threads.emplace_back(consumer_fn, target);
    }

    auto t0 = std::chrono::high_resolution_clock::now();

    for (auto &p : producer_threads)
    {
        p.join();
    }

    for (auto &c : consumer_threads)
    {
        c.join();
    }

    auto t1 = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double>(t1 - t0).count();
}

Result run_config(
    const std::string &name,
    int producers,
    int consumers,
    int threads,
    std::function<double(int, int)> runner)
{
    std::vector<double> times;

    for (int it = 0; it < ITERATIONS; ++it)
    {
        double time = runner(producers, consumers);
        times.push_back(time);

        std::cout << "Executed " << name << " with " << producers << " producer(s) and " << consumers
                  << " consumer(s) (iteration " << (it + 1) << "): " << std::fixed << std::setprecision(6) << time
                  << "s" << std::endl;
    }

    // Sort times and discard the min and max values to remove outliers.
    std::sort(times.begin(), times.end());
    if (times.size() >= 3)
    {
        times.erase(times.begin());
        times.pop_back();
    }

    double sum = 0;
    for (double time : times)
    {
        sum += time;
    }

    double mean = sum / times.size();

    Result result{name, threads, producers, consumers, TOTAL_MESSAGES, mean, TOTAL_MESSAGES / mean};
    return result;
}

int main()
{
    std::vector<TestConfig> tests = {
        {"SPSC", 1, 1},           {"MPSC", 1, 1},           {"MPSC", 2, 1},
        {"MPSC", 4, 1},           {"MPSC", 8, 1},           {"MPSC", 16, 1},
        {"SPMC", 1, 1},           {"SPMC", 1, 2},           {"SPMC", 1, 4},
        {"SPMC", 1, 8},           {"SPMC", 1, 16},          {"MPMC", 1, 1},
        {"MPMC", 2, 2},           {"MPMC", 4, 4},           {"MPMC", 8, 8},
        {"MPMC", 16, 16},         {"MPMC", 2, 1},           {"MPMC", 4, 1},
        {"MPMC", 8, 1},           {"MPMC", 16, 1},          {"MPMC", 1, 2},
        {"MPMC", 1, 4},           {"MPMC", 1, 8},           {"MPMC", 1, 16},
        {"Mutex", 1, 1},          {"Mutex", 2, 2},          {"Mutex", 4, 4},
        {"Mutex", 8, 8},          {"Mutex", 16, 16},        {"Mutex", 2, 1},
        {"Mutex", 4, 1},          {"Mutex", 8, 1},          {"Mutex", 16, 1},
        {"Mutex", 1, 2},          {"Mutex", 1, 4},          {"Mutex", 1, 8},
        {"Mutex", 1, 16},         {"BoostLockfree", 1, 1},  {"BoostLockfree", 2, 2},
        {"BoostLockfree", 4, 4},  {"BoostLockfree", 8, 8},  {"BoostLockfree", 16, 16},
        {"BoostLockfree", 2, 1},  {"BoostLockfree", 4, 1},  {"BoostLockfree", 8, 1},
        {"BoostLockfree", 16, 1}, {"BoostLockfree", 1, 2},  {"BoostLockfree", 1, 4},
        {"BoostLockfree", 1, 8},  {"BoostLockfree", 1, 16},
    };

    std::vector<Result> results;

    for (auto &test : tests)
    {
        auto runner = [&](int producers, int consumers) -> double
        {
            if (test._name == "SPSC")
            {
                return run_template_fixed_total<SPSC_Ring<int>>(producers, consumers);
            }
            else if (test._name == "MPSC")
            {
                return run_template_fixed_total<MPSC_Queue<int>>(producers, consumers);
            }
            else if (test._name == "SPMC")
            {
                return run_template_fixed_total<SPMC_Queue<int>>(producers, consumers);
            }
            else if (test._name == "MPMC")
            {
                return run_template_fixed_total<MPMC_Queue<int>>(producers, consumers);
            }
            else if (test._name == "Mutex")
            {
                return run_template_fixed_total<MutexQueue<int>>(producers, consumers);
            }
            else if (test._name == "BoostLockfree")
            {
                return run_template_fixed_total<BoostLockfreeWrapper<int>>(producers, consumers);
            }

            return 0;
        };

        results.push_back(
            run_config(test._name, test._producers, test._consumers, test._producers + test._consumers, runner));
    }

    // Print results.
    std::cout << "\n=== Benchmark Results ===\n";
    for (auto &r : results)
    {
        std::cout << "=> " << r._pattern << " with " << r._producers << " producer(s) and " << r._consumers
                  << " consumer(s): " << std::fixed << std::setprecision(6) << r._mean_execution_time_in_seconds << "s"
                  << std::endl;
    }

    // Write CSV file.
    std::filesystem::path result_dir = "results";
    std::filesystem::create_directories(result_dir);

    std::filesystem::path result_filepath = result_dir / "results.csv";
    std::ofstream ofs(result_filepath);
    ofs << "pattern,threads,producers,consumers,total_msgs,mean_execution_time_in_seconds,operations_per_second"
        << std::endl;

    for (auto &r : results)
    {
        ofs << r._pattern << "," << r._threads << "," << r._producers << "," << r._consumers << "," << r._total_msgs
            << "," << std::fixed << std::setprecision(6) << r._mean_execution_time_in_seconds << ","
            << r._operations_per_second << std::endl;
    }

    ofs.close();
    std::cout << "Results written to " << result_filepath.c_str() << std::endl;

    return 0;
}
