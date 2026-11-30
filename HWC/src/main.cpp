#include <iostream>
#include <memory>
#include <string>

import dynamic_set;
import set_implementation;
import vector_implementation;
import avl_implementation;
import segment_tree_implementation;
import treap_implementation;
import sqrt_implementation;

using DynamicSetPtr = std::unique_ptr<DynamicSet>;

DynamicSetPtr make_set(const std::string &name)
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

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        std::cerr << "Usage: " << argv[0] << " <set|vector|avl|segment|treap|sqrt>\n";
        return 1;
    }

    DynamicSetPtr ds = make_set(argv[1]);
    if (!ds)
    {
        std::cerr << "Unknown structure: " << argv[1] << "\n";
        return 1;
    }

    char cmd;
    while (std::cin >> cmd)
    {
        switch (cmd)
        {
        case 'k': {
            int x;
            std::cin >> x;
            ds->insert(x);
            break;
        }
        case 'q': {
            int l, r;
            std::cin >> l >> r;
            std::cout << ds->count_in_range(l, r) << '\n';
            break;
        }
        case 'm': {
            int i;
            std::cin >> i;
            auto v = ds->kth(static_cast<std::ptrdiff_t>(i));
            if (v)
                std::cout << *v << '\n';
            break;
        }
        case 'n': {
            int x;
            std::cin >> x;
            std::cout << ds->count_less(x) << '\n';
            break;
        }
        }
    }
    return 0;
}