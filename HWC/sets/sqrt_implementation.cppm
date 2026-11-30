module;

#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

export module sqrt_implementation;

import dynamic_set;

// Implementation based on sqrt-decomposition.
// The set is stored as a list of sorted blocks; every block is non-empty,
// and all keys of a block are less than all keys of the next block.
// A block that grows beyond kMaxBlockSize is split into two halves,
// so the block size stays Theta(B) and the number of blocks is O(n / B).
//
// insert:                O(log(n / B) + B + n / B)  (binary search over blocks,
//                        insertion into a block, insertion of a new block)
// count_less/in_range:   O(n / B + log B)           (scan over block sizes)
// kth:                   O(n / B)
// With B ~ sqrt(n) every operation takes O(sqrt(n)).
export class SqrtDecompositionImplementation final : public DynamicSet
{
  public:
    void insert(int x) override
    {
        if (blocks_.empty())
        {
            blocks_.push_back({x});
            size_ = 1;
            return;
        }
        const std::size_t b = find_block(x);
        std::vector<int> &block = blocks_[b];
        const auto it = std::lower_bound(block.begin(), block.end(), x);
        if (it != block.end() && *it == x)
        {
            return; // Already present.
        }
        block.insert(it, x);
        ++size_;
        if (block.size() > kMaxBlockSize)
        {
            split(b);
        }
    }

    std::ptrdiff_t count_in_range(int l, int r) const override
    {
        if (l >= r)
        {
            return 0;
        }
        // (l, r] = {keys <= r} \ {keys <= l}
        return count_before(r, true) - count_before(l, true);
    }

    std::optional<int> kth(std::ptrdiff_t i) const override
    {
        if (i < 1 || i > size_)
        {
            return std::nullopt;
        }
        for (const std::vector<int> &block : blocks_)
        {
            const auto block_size = static_cast<std::ptrdiff_t>(block.size());
            if (i <= block_size)
            {
                return block[static_cast<std::size_t>(i - 1)];
            }
            i -= block_size; // Skip the whole block.
        }
        return std::nullopt; // Unreachable for a consistent structure.
    }

    std::ptrdiff_t count_less(int x) const override
    {
        return count_before(x, false);
    }

  private:
    static constexpr std::size_t kMaxBlockSize = 1024;

    // Index of the first block whose last key is >= x.
    // If there is no such block, x is larger than everything,
    // so it belongs to the last block.
    std::size_t find_block(int x) const
    {
        const auto it = std::lower_bound(blocks_.begin(), blocks_.end(), x,
                                         [](const std::vector<int> &block, int value) { return block.back() < value; });
        if (it == blocks_.end())
        {
            return blocks_.size() - 1;
        }
        return static_cast<std::size_t>(it - blocks_.begin());
    }

    // Splits the block b into two halves.
    void split(std::size_t b)
    {
        std::vector<int> &block = blocks_[b];
        const auto mid = block.begin() + static_cast<std::ptrdiff_t>(block.size() / 2);
        std::vector<int> right(mid, block.end());
        block.erase(mid, block.end());
        // `block` becomes invalid after this call, but it is not used anymore.
        blocks_.insert(blocks_.begin() + static_cast<std::ptrdiff_t>(b) + 1, std::move(right));
    }

    // Number of keys < x (inclusive == false) or <= x (inclusive == true).
    // A separate flag is used instead of "x + 1" to avoid overflow at INT_MAX.
    std::ptrdiff_t count_before(int x, bool inclusive) const
    {
        std::ptrdiff_t result = 0;
        for (const std::vector<int> &block : blocks_)
        {
            const bool whole_block = inclusive ? (block.back() <= x) : (block.back() < x);
            if (whole_block)
            {
                result += static_cast<std::ptrdiff_t>(block.size());
                continue;
            }
            // This is the only block that is partially counted; the rest are larger.
            const auto it = inclusive ? std::upper_bound(block.begin(), block.end(), x)
                                      : std::lower_bound(block.begin(), block.end(), x);
            result += it - block.begin();
            break;
        }
        return result;
    }

    std::vector<std::vector<int>> blocks_; // Non-empty sorted blocks, ordered between each other.
    std::ptrdiff_t size_ = 0;              // Total number of keys.
};