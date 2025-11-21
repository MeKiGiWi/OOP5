#include <chrono>
#include <iostream>
#include <string>

#include "custom_forward_list.hpp"
#include "memory_resource.hpp"

struct ComplexType {
    int id;
    std::string name;
    double value;

    ComplexType(int i, const std::string& n, double v)
        : id(i), name(n), value(v) {}

    friend std::ostream& operator<<(std::ostream& os, const ComplexType& ct) {
        os << "{id: " << ct.id << ", name: " << ct.name
           << ", value: " << ct.value << "}";
        return os;
    }

    bool operator==(const ComplexType& other) const {
        return id == other.id && name == other.name && value == other.value;
    }
};

int main() {
    FixedBlockMemoryResource memory_resource(1024, 16);
    {
        CustomForwardList<int> int_list(&memory_resource);

        std::cout << "count of free blocks: "
                  << memory_resource.get_free_blocks_count() << std::endl;
        std::cout << "count of busy blocks: "
                  << memory_resource.get_used_blocks_count() << std::endl;
        std::cout << (int_list.empty() ? "yes" : "no") << std::endl;
        std::cout << std::endl;
        int_list.push_front(40);
        int_list.push_front(30);
        int_list.push_front(20);
        int_list.push_front(10);

        std::cout << "count of free blocks: "
                  << memory_resource.get_free_blocks_count() << std::endl;
        std::cout << "count of busy blocks: "
                  << memory_resource.get_used_blocks_count() << std::endl;
        std::cout << (int_list.empty() ? "yes" : "no") << std::endl;
        std::cout << "List elements: ";
        for (const auto& item : int_list) {
            std::cout << item << " ";
        }
        std::cout << std::endl;
        std::cout << std::endl;

        int_list.push_front(60);
        int_list.push_front(50);
        std::cout << "count of free blocks: "
                  << memory_resource.get_free_blocks_count() << std::endl;
        std::cout << "count of busy blocks: "
                  << memory_resource.get_used_blocks_count() << std::endl;
        std::cout << (int_list.empty() ? "yes" : "no") << std::endl;
        std::cout << "List elements: ";
        for (const auto& item : int_list) {
            std::cout << item << " ";
        }
        return 0;
    }
}