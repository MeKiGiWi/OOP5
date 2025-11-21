#include "../include/memory_resource.hpp"

#include <gtest/gtest.h>

#include <string>

#include "../src/custom_forward_list.hpp"

TEST(MemoryResourceTest, BasicAllocation) {
    FixedBlockMemoryResource mr(1024, 8);
    EXPECT_EQ(mr.get_free_blocks_count(), 8);
    EXPECT_EQ(mr.get_used_blocks_count(), 0);
    void* ptr1 = mr.allocate(sizeof(int), alignof(int));
    EXPECT_NE(ptr1, nullptr);
    EXPECT_EQ(mr.get_free_blocks_count(), 7);
    EXPECT_EQ(mr.get_used_blocks_count(), 1);
    mr.deallocate(ptr1, sizeof(int), alignof(int));
    EXPECT_EQ(mr.get_free_blocks_count(), 8);
    EXPECT_EQ(mr.get_used_blocks_count(), 0);
}

TEST(MemoryResourceTest, MultipleAllocations) {
    FixedBlockMemoryResource mr(1024, 4);
    void* ptrs[4];
    for (int i = 0; i < 4; ++i) {
        ptrs[i] = mr.allocate(sizeof(int), alignof(int));
        EXPECT_NE(ptrs[i], nullptr);
        EXPECT_EQ(mr.get_free_blocks_count(), 3 - i);
        EXPECT_EQ(mr.get_used_blocks_count(), i + 1);
    }
    EXPECT_THROW(mr.allocate(sizeof(int), alignof(int)), std::bad_alloc);
    for (int i = 0; i < 4; ++i) {
        mr.deallocate(ptrs[i], sizeof(int), alignof(int));
    }
    EXPECT_EQ(mr.get_free_blocks_count(), 4);
    EXPECT_EQ(mr.get_used_blocks_count(), 0);
}

TEST(CustomForwardListTest, IntOperations) {
    FixedBlockMemoryResource mr(1024, 10);
    CustomForwardList<int> list(&mr);

    EXPECT_TRUE(list.empty());
    list.push_front(10);
    list.push_front(20);
    list.push_front(30);
    EXPECT_FALSE(list.empty());
    EXPECT_EQ(list.front(), 30);
    auto it = list.begin();
    EXPECT_EQ(*it, 30);
    ++it;
    EXPECT_EQ(*it, 20);
    ++it;
    EXPECT_EQ(*it, 10);
    ++it;
    EXPECT_EQ(it, list.end());
    list.pop_front();
    EXPECT_EQ(list.front(), 20);
}

TEST(CustomForwardListTest, ComplexTypeOperations) {
    struct TestType {
        int id;
        std::string name;

        TestType(int i, const std::string& n) : id(i), name(n) {}

        bool operator==(const TestType& other) const {
            return id == other.id && name == other.name;
        }
    };

    FixedBlockMemoryResource mr(1024, 10);
    CustomForwardList<TestType> list(&mr);

    EXPECT_TRUE(list.empty());
    list.push_front(TestType(1, "first"));
    list.push_front(TestType(2, "second"));
    EXPECT_FALSE(list.empty());
    EXPECT_EQ(list.front().id, 2);
    EXPECT_EQ(list.front().name, "second");
    auto it = list.begin();
    EXPECT_EQ(it->id, 2);
    EXPECT_EQ(it->name, "second");
    ++it;
    EXPECT_EQ(it->id, 1);
    EXPECT_EQ(it->name, "first");
    ++it;
    EXPECT_EQ(it, list.end());
}

TEST(CustomForwardListTest, InsertAfter) {
    FixedBlockMemoryResource mr(1024, 10);
    CustomForwardList<int> list(&mr);

    list.push_front(3);
    list.push_front(1);
    auto it = list.begin();
    list.insert_after(it, 2);
    auto check_it = list.begin();
    EXPECT_EQ(*check_it, 1);
    ++check_it;
    EXPECT_EQ(*check_it, 2);
    ++check_it;
    EXPECT_EQ(*check_it, 3);
    ++check_it;
    EXPECT_EQ(check_it, list.end());
}

TEST(CustomForwardListTest, MoveSemantics) {
    FixedBlockMemoryResource mr(1024, 10);
    CustomForwardList<std::string> list(&mr);

    std::string str = "test";
    list.push_front(std::move(str));
    EXPECT_EQ(list.front(), "test");
    EXPECT_EQ(str, "");
}

TEST(CustomForwardListTest, DestructorCleanup) {
    FixedBlockMemoryResource* mr = new FixedBlockMemoryResource(1024, 10);
    {
        CustomForwardList<int> list(mr);
        list.push_front(1);
        list.push_front(2);
        list.push_front(3);

        EXPECT_EQ(mr->get_used_blocks_count(), 3);
        EXPECT_EQ(mr->get_free_blocks_count(), 7);
    }
    EXPECT_EQ(mr->get_used_blocks_count(), 0);
    EXPECT_EQ(mr->get_free_blocks_count(), 10);
    delete mr;
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}