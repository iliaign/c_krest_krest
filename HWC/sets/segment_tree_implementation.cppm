module;

#include <cstddef>
#include <limits>
#include <memory>
#include <optional>

export module segment_tree_implementation;

import dynamic_set;

// Implementation based on a dynamic (sparse) segment tree over the whole int range.
// A node covers a segment of values and stores how many keys lie in it.
// Nodes are created lazily, so memory is O(n * log C), where C = 2^32.
// All operations work in O(log C) = O(32) time.
export class SegmentTreeImplementation final : public DynamicSet
{
  public:
    void insert(int x) override
    {
        insert(root_, kLow, kHigh, x);
    }

    std::ptrdiff_t count_in_range(int l, int r) const override
    {
        if (l >= r)
        {
            return 0;
        }
        // (l, r] = {keys <= r} \ {keys <= l}
        return count_up_to(r) - count_up_to(l);
    }

    std::optional<int> kth(std::ptrdiff_t i) const override
    {
        if (i < 1 || i > node_count(root_))
        {
            return std::nullopt;
        }
        const Node *cur = root_.get();
        long long lo = kLow;
        long long hi = kHigh;
        while (lo < hi)
        {
            const long long mid = lo + (hi - lo) / 2;
            const std::ptrdiff_t left_count = node_count(cur->left);
            if (i <= left_count)
            {
                cur = cur->left.get();
                hi = mid;
            }
            else
            {
                i -= left_count;
                cur = cur->right.get();
                lo = mid + 1;
            }
        }
        return static_cast<int>(lo);
    }

    std::ptrdiff_t count_less(int x) const override
    {
        // long long is used so that x - 1 does not overflow at INT_MIN.
        return count_up_to(static_cast<long long>(x) - 1);
    }

  private:
    static constexpr long long kLow = std::numeric_limits<int>::min();
    static constexpr long long kHigh = std::numeric_limits<int>::max();

    struct Node
    {
        std::ptrdiff_t count = 0; // Number of keys in the segment of this node.
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;
    };

    using NodePtr = std::unique_ptr<Node>;

    static std::ptrdiff_t node_count(const NodePtr &n)
    {
        return n ? n->count : 0;
    }

    // Returns true if x was actually added (it was not present before).
    static bool insert(NodePtr &node, long long lo, long long hi, long long x)
    {
        if (!node)
        {
            node = std::make_unique<Node>();
        }
        if (lo == hi)
        {
            if (node->count != 0)
            {
                return false; // Already present.
            }
            node->count = 1;
            return true;
        }
        const long long mid = lo + (hi - lo) / 2;
        const bool added = (x <= mid) ? insert(node->left, lo, mid, x) : insert(node->right, mid + 1, hi, x);
        if (added)
        {
            ++node->count;
        }
        return added;
    }

    // Number of keys <= x.
    std::ptrdiff_t count_up_to(long long x) const
    {
        if (x < kLow)
        {
            return 0;
        }
        std::ptrdiff_t result = 0;
        const Node *cur = root_.get();
        long long lo = kLow;
        long long hi = kHigh;
        // Invariant: x >= lo.
        while (cur != nullptr)
        {
            if (x >= hi)
            {
                result += cur->count; // The whole segment is <= x.
                break;
            }
            const long long mid = lo + (hi - lo) / 2;
            if (x <= mid)
            {
                cur = cur->left.get();
                hi = mid;
            }
            else
            {
                result += node_count(cur->left); // The whole left half is <= x.
                cur = cur->right.get();
                lo = mid + 1;
            }
        }
        return result;
    }

    NodePtr root_;
};