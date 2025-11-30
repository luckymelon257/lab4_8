/*
 * Kravchuk Bohdan lab4_8
 * MSVC (C++20)
 */

#include <iostream>
#include <vector>
#include <string>
#include <shared_mutex>
#include <thread>
#include <mutex>
#include <random>
#include <fstream>
#include <sstream>
#include <array>
#include <chrono>
#include <iomanip>

class DataStructure {
private:
    std::array<int, 3> data{ 0, 0, 0 };
    mutable std::array<std::shared_mutex, 3> mutexes;

public:
    void write(int index, int value) {
        if (index < 0 || index >= 3) return;
        std::unique_lock<std::shared_mutex> lock(mutexes[index]);
        data[index] = value;
    }

    int read(int index) const {
        if (index < 0 || index >= 3) return -1;

        std::shared_lock<std::shared_mutex> lock(mutexes[index]);
        
        return data[index];
    }

    operator std::string() const {
        std::shared_lock<std::shared_mutex> l0(mutexes[0]);
        std::shared_lock<std::shared_mutex> l1(mutexes[1]);
        std::shared_lock<std::shared_mutex> l2(mutexes[2]);

        std::stringstream ss;
        ss << "[" << data[0] << ", " << data[1] << ", " << data[2] << "]";

        return ss.str();
    }
};

enum OperationType { OP_READ0, OP_WRITE0, OP_READ1, OP_WRITE1, OP_READ2, OP_WRITE2, OP_STRING };

void generate_test_file(const std::string& filename, int count, const std::vector<double>& weights) {
    std::ofstream file(filename);
    std::mt19937 gen(42); 
    std::discrete_distribution<> dist(weights.begin(), weights.end());

    for (int i = 0; i < count; ++i) {
        int op = dist(gen);
        switch (op) {
        case OP_READ0:  file << "read 0\n"; break;
        case OP_WRITE0: file << "write 0 1\n"; break;
        case OP_READ1:  file << "read 1\n"; break;
        case OP_WRITE1: file << "write 1 1\n"; break;
        case OP_READ2:  file << "read 2\n"; break;
        case OP_WRITE2: file << "write 2 1\n"; break;
        case OP_STRING: file << "string\n"; break;
        }
    }
}

void worker(DataStructure& ds, const std::string& filename) {
    std::ifstream file(filename);
    std::string line, cmd;
    int idx, val;

    while (std::getline(file, line)) {
        std::stringstream ss(line);
        ss >> cmd;

        if (cmd == "write") {
            ss >> idx >> val;
            ds.write(idx, val);
        }
        else if (cmd == "read") {
            ss >> idx;
            volatile int res = ds.read(idx); 
            (void)res;
        }
        else if (cmd == "string") {
            std::string s = ds;

            if (s.empty()) volatile int x = 0;
        }
    }
}

void run_benchmark(const std::string& scenario_name, int num_threads, const std::vector<double>& weights) {
    const int OPS_PER_THREAD = 100000;
    DataStructure ds;
    std::vector<std::thread> threads;
    std::vector<std::string> filenames;

    for (int i = 0; i < num_threads; ++i) {
        std::string fname = scenario_name + "_" + std::to_string(num_threads) + "t_" + std::to_string(i) + ".txt";
        generate_test_file(fname, OPS_PER_THREAD, weights);
        filenames.push_back(fname);
    }

    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(worker, std::ref(ds), filenames[i]);
    }

    for (auto& t : threads) {
        t.join();
    }

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> duration = end - start;

    std::cout << "Scenario: " << std::left << std::setw(15) << scenario_name
        << "| Threads: " << num_threads
        << "| Time: " << std::fixed << std::setprecision(2) << duration.count() << " ms" << std::endl;
}

int main() {
    std::vector<double> variant8_weights = { 20, 10, 25, 10, 20, 10, 5 };

    std::vector<double> equal_weights = { 1, 1, 1, 1, 1, 1, 1 };

    std::vector<double> worst_weights = { 0, 10, 0, 10, 0, 0, 80 };

    std::cout << "--- Starting Benchmarks ---\n";

    run_benchmark("Variant8", 1, variant8_weights);
    run_benchmark("Variant8", 2, variant8_weights);
    run_benchmark("Variant8", 3, variant8_weights);
    std::cout << "-------------------------\n";

    run_benchmark("Equal", 1, equal_weights);
    run_benchmark("Equal", 2, equal_weights);
    run_benchmark("Equal", 3, equal_weights);
    std::cout << "-------------------------\n";

    run_benchmark("WorstCase", 1, worst_weights);
    run_benchmark("WorstCase", 2, worst_weights);
    run_benchmark("WorstCase", 3, worst_weights);

    return 0;
}