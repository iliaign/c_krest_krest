module;

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <random>
#include <utility>

export module treap_implementation;

import dynamic_set;

// Implementation based on a treap (randomized BST + heap by priority).
// Each node stores the size of its subtree, so that all queries
// (count_less, count_in_range, kth) work in O(log n) expected time.
export class TreapImplementation final : public DynamicSet
{
  public:
    void insert(int x) override
    {
        if (contains(x))
        {
            return; // Duplicates are ignored.
        }
        NodePtr less;
        NodePtr greater_or_equal;
        split(std::move(root_), x, less, greater_or_equal); // less: keys < x
        NodePtr node = std::make_unique<Node>(x, rng_());
        root_ = merge(merge(std::move(less), std::move(node)), std::move(greater_or_equal));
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
        if (i < 1 || i > node_size(root_))
        {
            return std::nullopt;
        }
        const Node *cur = root_.get();
        while (cur != nullptr)
        {
            const std::ptrdiff_t left_size = node_size(cur->left);
            if (i <= left_size)
            {
                cur = cur->left.get();
            }
            else if (i == left_size + 1)
            {
                return cur->key;
            }
            else
            {
                i -= left_size + 1;
                cur = cur->right.get();
            }
        }
        return std::nullopt; // Unreachable for a consistent tree.
    }

    std::ptrdiff_t count_less(int x) const override
    {
        return count_before(x, false);
    }

  private:
    struct Node
    {
        Node(int k, std::uint32_t p) : key(k), priority(p)
        {
        }

        int key;
        std::uint32_t priority;
        std::ptrdiff_t size = 1;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;
    };

    using NodePtr = std::unique_ptr<Node>;

    static std::ptrdiff_t node_size(const NodePtr &n)
    {
        return n ? n->size : 0;
    }

    static void update(Node &n)
    {
        n.size = 1 + node_size(n.left) + node_size(n.right);
    }

    // Splits the tree into two: keys < x go to `less`, keys >= x go to `greater_or_equal`.
    static void split(NodePtr node, int x, NodePtr &less, NodePtr &greater_or_equal)
    {
        if (!node)
        {
            less = nullptr;
            greater_or_equal = nullptr;
            return;
        }
        if (node->key < x)
        {
            // The node and its left subtree go to `less`; split the right subtree.
            split(std::move(node->right), x, node->right, greater_or_equal);
            update(*node);
            less = std::move(node);
        }
        else
        {
            split(std::move(node->left), x, less, node->left);
            update(*node);
            greater_or_equal = std::move(node);
        }
    }

    // Merges two trees; all keys in `a` must be less than all keys in `b`.
    static NodePtr merge(NodePtr a, NodePtr b)
    {
        if (!a)
        {
            return b;
        }
        if (!b)
        {
            return a;
        }
        if (a->priority > b->priority)
        {
            a->right = merge(std::move(a->right), std::move(b));
            update(*a);
            return a;
        }
        b->left = merge(std::move(a), std::move(b->left));
        update(*b);
        return b;
    }

    bool contains(int x) const
    {
        const Node *cur = root_.get();
        while (cur != nullptr)
        {
            if (x < cur->key)
            {
                cur = cur->left.get();
            }
            else if (x > cur->key)
            {
                cur = cur->right.get();
            }
            else
            {
                return true;
            }
        }
        return false;
    }

    // Number of keys < x (inclusive == false) or <= x (inclusive == true).
    std::ptrdiff_t count_before(int x, bool inclusive) const
    {
        std::ptrdiff_t result = 0;
        const Node *cur = root_.get();
        while (cur != nullptr)
        {
            const bool goes_left = inclusive ? (x < cur->key) : (x <= cur->key);
            if (goes_left)
            {
                cur = cur->left.get();
            }
            else
            {
                result += node_size(cur->left) + 1;
                cur = cur->right.get();
            }
        }
        return result;
    }

    NodePtr root_;
    std::mt19937 rng_{std::random_device{}()};
};