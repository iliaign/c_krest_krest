#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <vector>

import dynamic_set;
import set_implementation;
import vector_implementation;
import avl_implementation;
import segment_tree_implementation;
import treap_implementation;
import sqrt_implementation;

namespace
{
using Clock = std::chrono::steady_clock;

double elapsed_ms(Clock::time_point start)
{
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

std::unique_ptr<DynamicSet> make_set(const std::string &name)
{
    if (name == "set")
        return std::make_unique<SetImplementation>();
    if (name == "vector")
        return std::make_unique<VectorImplementation>();
    if (name == "avl")
        return std::make_unique<AVLImplementation>();
    if (name == "segment")
        return std::make_unique<SegmentTreeImplementation>();
    if (name == "treap")
        return std::make_unique<TreapImplementation>();
    if (name == "sqrt")
        return std::make_unique<SqrtDecompositionImplementation>();
    return nullptr;
}

// --- Key distributions ------------------------------------------------------

enum class Distribution
{
    Uniform,
    Sequential,
    Ascending,
    Descending,
    Clustered,
    Dense,
};

Distribution parse_distribution(const std::string &s)
{
    if (s == "uniform")
        return Distribution::Uniform;
    if (s == "sequential")
        return Distribution::Sequential;
    if (s == "ascending")
        return Distribution::Ascending;
    if (s == "descending")
        return Distribution::Descending;
    if (s == "clustered")
        return Distribution::Clustered;
    if (s == "dense")
        return Distribution::Dense;
    std::cerr << "Unknown distribution: " << s << "\n";
    std::exit(1);
}

class KeyGen
{
  public:
    KeyGen(Distribution d, int n, std::uint32_t seed)
        : dist_(d), rng_(seed), uniform_(-1'000'000'000, 1'000'000'000), dense_(0, 2 * n - 1),
          center_index_(0, kClusters - 1), normal_(0.0, 1000.0)
    {
        std::uniform_int_distribution<int> center(-900'000'000, 900'000'000);
        for (int &c : centers_)
            c = center(rng_);
        if (dist_ == Distribution::Descending)
            next_seq_ = n;
    }

    int next_insert()
    {
        switch (dist_)
        {
        case Distribution::Sequential:
        case Distribution::Ascending:
            return next_seq_++;
        case Distribution::Descending:
            return next_seq_--;
        default:
            return sample();
        }
    }

    int next_query()
    {
        if (dist_ == Distribution::Sequential || dist_ == Distribution::Ascending || dist_ == Distribution::Descending)
        {
            const int hi = std::max(std::abs(next_seq_), 1);
            return std::uniform_int_distribution<int>(0, hi)(rng_);
        }
        return sample();
    }

    std::mt19937 &rng()
    {
        return rng_;
    }

  private:
    static constexpr int kClusters = 8;

    int sample()
    {
        switch (dist_)
        {
        case Distribution::Uniform:
            return uniform_(rng_);
        case Distribution::Clustered:
            return centers_[center_index_(rng_)] + static_cast<int>(normal_(rng_));
        case Distribution::Dense:
            return dense_(rng_);
        default:
            break;
        }
        return 0;
    }

    Distribution dist_;
    std::mt19937 rng_;
    std::uniform_int_distribution<int> uniform_;
    std::uniform_int_distribution<int> dense_;
    std::uniform_int_distribution<int> center_index_;
    std::normal_distribution<double> normal_;
    int centers_[kClusters] = {};
    int next_seq_ = 0;
};

// --- Workload (ровно ваш интерфейс) -----------------------------------------

enum class OpType : std::uint8_t
{
    Insert,
    CountLess,
    CountRange,
    Kth,
};

struct Op
{
    OpType type;
    int a = 0;
    int b = 0;
    std::ptrdiff_t k = 0;
};

struct Workload
{
    std::vector<int> build;
    std::vector<Op> ops;
};

Workload make_workload(Distribution d, int n, double insert_ratio, int ops_count)
{
    KeyGen gen(d, n, 20240u + static_cast<std::uint32_t>(n));
    Workload w;
    w.build.reserve(n);
    for (int i = 0; i < n; ++i)
        w.build.push_back(gen.next_insert());

    std::uniform_real_distribution<double> coin(0.0, 1.0);
    std::uniform_int_distribution<int> query_kind(0, 2);
    std::ptrdiff_t inserted = n;

    w.ops.reserve(ops_count);
    for (int i = 0; i < ops_count; ++i)
    {
        Op op;
        if (coin(gen.rng()) < insert_ratio)
        {
            op.type = OpType::Insert;
            op.a = gen.next_insert();
            ++inserted;
        }
        else
        {
            switch (query_kind(gen.rng()))
            {
            case 0:
                op.type = OpType::CountLess;
                op.a = gen.next_query();
                break;
            case 1:
                op.type = OpType::CountRange;
                op.a = gen.next_query();
                op.b = gen.next_query();
                if (op.a > op.b)
                    std::swap(op.a, op.b);
                break;
            default:
                op.type = OpType::Kth;
                op.k = std::uniform_int_distribution<std::ptrdiff_t>(1, inserted)(gen.rng());
                break;
            }
        }
        w.ops.push_back(op);
    }
    return w;
}

// --- Running -----------------------------------------------------------------

void print_row(const std::string &name, const std::string &dist, int n, double ratio, int rep, const char *phase,
               std::size_t ops, std::size_t completed, double ms, std::uint64_t checksum)
{
    const double throughput = ms > 0.0 ? static_cast<double>(completed) / (ms / 1000.0) : 0.0;
    std::printf("%s,%s,%d,%.2f,%d,%s,%zu,%zu,%.3f,%.1f,%llu\n", name.c_str(), dist.c_str(), n, ratio, rep, phase, ops,
                completed, ms, throughput, static_cast<unsigned long long>(checksum));
    std::fflush(stdout);
}

void run_one(const std::string &name, const std::string &dist, int n, double ratio, int rep, const Workload &w,
             double budget_ms)
{
    auto set = make_set(name);

    const auto build_start = Clock::now();
    for (int x : w.build)
        set->insert(x);
    print_row(name, dist, n, ratio, rep, "build", w.build.size(), w.build.size(), elapsed_ms(build_start), 0);

    std::uint64_t checksum = 0;
    std::size_t done = 0;
    const auto start = Clock::now();
    for (; done < w.ops.size(); ++done)
    {
        if ((done & 63) == 0 && elapsed_ms(start) > budget_ms)
            break;
        const Op &op = w.ops[done];
        switch (op.type)
        {
        case OpType::Insert:
            set->insert(op.a);
            break;
        case OpType::CountLess:
            checksum += static_cast<std::uint64_t>(set->count_less(op.a));
            break;
        case OpType::CountRange:
            checksum += static_cast<std::uint64_t>(set->count_in_range(op.a, op.b));
            break;
        case OpType::Kth: {
            const auto v = set->kth(op.k);
            checksum += v ? static_cast<std::uint64_t>(static_cast<std::int64_t>(*v)) : 0;
            break;
        }
        }
    }
    print_row(name, dist, n, ratio, rep, "mixed", w.ops.size(), done, elapsed_ms(start), checksum);
}

// --- Сценарии ---------------------------------------------------------------

struct Scenario
{
    std::string name; // метка для лога
    std::vector<std::string> dists;
    std::vector<int> sizes;
    std::vector<double> ratios;
    std::vector<std::string> structs;
    int ops;
    int reps;
    double budget_ms;
};

std::vector<Scenario> default_scenarios()
{
    const std::vector<std::string> all_structs = {"set", "vector", "avl", "segment", "treap", "sqrt"};

    return {
        // A: базовый mixed — общая картина
        {"A_basic",
         {"uniform", "sequential", "clustered", "dense"},
         {1000, 10000, 100000},
         {0.1, 0.5, 0.9},
         all_structs,
         20000,
         3,
         5000.0},

        // B: adversarial order — где vector проигрывает avl/treap
        {"B_adversarial",
         {"ascending", "descending"},
         {100000, 1000000},
         {1.0},
         {"set", "vector", "avl", "treap", "sqrt"},
         20000,
         3,
         10000.0},

        // C: offline — где segment выигрывает
        {"C_offline",
         {"uniform", "dense"},
         {100000, 1000000},
         {0.0},
         {"vector", "avl", "segment", "sqrt"},
         50000,
         3,
         10000.0},

        // D: insert-heavy — где sqrt выигрывает
        {"D_insert_heavy",
         {"uniform", "dense"},
         {100000, 1000000},
         {0.9},
         {"vector", "avl", "segment", "treap", "sqrt"},
         20000,
         3,
         10000.0},

        // E: kth-heavy — где vector выигрывает на kth
        {"E_kth_heavy",
         {"uniform"},
         {1000000},
         {0.0},
         {"vector", "avl", "segment", "treap", "sqrt"},
         200000,
         3,
         15000.0},
    };
}
} // namespace

int main()
{
    std::printf("structure,distribution,n,insert_ratio,rep,phase,ops,completed_ops,time_ms,"
                "throughput_ops_s,checksum\n");

    for (const Scenario &sc : default_scenarios())
    {
        std::cerr << "\n=== Scenario: " << sc.name << " ===\n";
        for (const std::string &dist_name : sc.dists)
        {
            const Distribution dist = parse_distribution(dist_name);
            for (int n : sc.sizes)
            {
                for (double ratio : sc.ratios)
                {
                    const Workload w = make_workload(dist, n, ratio, sc.ops);
                    for (const std::string &name : sc.structs)
                    {
                        if (!make_set(name))
                        {
                            std::cerr << "Unknown structure: " << name << "\n";
                            return 1;
                        }
                        std::cerr << sc.name << " " << dist_name << " n=" << n << " ratio=" << ratio << " " << name
                                  << "\n";
                        for (int rep = 0; rep < sc.reps; ++rep)
                            run_one(name, dist_name, n, ratio, rep, w, sc.budget_ms);
                    }
                }
            }
        }
    }
    return 0;
}