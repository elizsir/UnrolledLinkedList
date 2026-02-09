#include <unrolled_list.h>

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <vector>
#include <list>


TEST(UnrolledLinkedList, Empty) {
    unrolled_list<int> unrolled_list;

    ASSERT_TRUE(unrolled_list.empty());
}

TEST(UnrolledLinkedList, EmptyPushBackPopBack) {
    unrolled_list<int> unrolled_list;
    for(int i = 0; i < 20; ++i){
        unrolled_list.push_back(i);
    }

    for (int i = 0; i < 20; ++i){
        unrolled_list.pop_back();
    }

    ASSERT_TRUE(unrolled_list.empty());
}



TEST(UnrolledLinkedList, pushFrontClear) {
    std::list<int> std_list;
    unrolled_list<int> unrolled_list;

    for (int i = 0; i < 1000; ++i) {
        std_list.push_front(i);
        unrolled_list.push_front(i);
    }
    std_list.clear();
    unrolled_list.clear();

    ASSERT_THAT(unrolled_list, ::testing::ElementsAreArray(std_list));
}

TEST(UnrolledLinkedList, pushFrontInsert) {
    std::list<int> std_list;
    unrolled_list<int> unrolled_list;

    for (int i = 0; i < 1000; ++i) {
        std_list.push_front(i);
        unrolled_list.push_front(i);
    }
    std_list.insert(std_list.begin(), 10, 10);
    unrolled_list.insert(unrolled_list.begin(), 10, 10);

    ASSERT_THAT(unrolled_list, ::testing::ElementsAreArray(std_list));
}

TEST(UnrolledLinkedList, PushFrontIndex) {
    unrolled_list<int> unrolled_list;

    for (int i = 0; i < 1000; ++i) {
        unrolled_list.push_front(i);
    }
    ASSERT_EQ(unrolled_list[4], 995);
}

TEST(UnrolledLinkedList, PushBackIndex) {
    unrolled_list<int> unrolled_list;

    for (int i = 0; i < 1000; ++i) {
        unrolled_list.push_back(i);
    }
    ASSERT_EQ(unrolled_list[4], 4);
}





class NodeTag {};

class SomeObj {
public:
    static inline int CopiesCount = 0;
    static inline int DestructorCalled = 0;

    SomeObj() = default;

    SomeObj(SomeObj&&) {}

    SomeObj(const SomeObj&) {
        ++CopiesCount;
        if (CopiesCount == 3) {
            throw std::runtime_error("");
        }
    }

    ~SomeObj() {
        ++DestructorCalled;
    }
};

template<typename T>
class TestAllocator {
public:
    using value_type = T;
    using pointer = T*;
    using size_type = size_t;
    using is_always_equal = std::true_type;

    static inline int DeallocationCount = 0;
    static inline int ElementsDeallocated = 0;

    static inline int AllocationCount = 0;
    static inline int ElementsAllocated = 0;

    TestAllocator() = default;

    template<typename U>
    TestAllocator(const TestAllocator<U>& other) {
    }

    void deallocate(T* p, std::size_t n) {
        if constexpr (std::is_same_v<T, SomeObj>) {
            ++TestAllocator<SomeObj>::DeallocationCount;
            TestAllocator<SomeObj>::ElementsDeallocated += n;
        } else {
            ++TestAllocator<NodeTag>::DeallocationCount;
            TestAllocator<NodeTag>::ElementsDeallocated += n;
        }
        delete[] reinterpret_cast<char*>(p);
    }

    pointer allocate(size_type sz) {
        if constexpr (std::is_same_v<T, SomeObj>) {
            ++TestAllocator<SomeObj>::AllocationCount;
            TestAllocator<SomeObj>::ElementsAllocated += sz;
        } else {
            ++TestAllocator<NodeTag>::AllocationCount;
            TestAllocator<NodeTag>::ElementsAllocated += sz;
        }
        return reinterpret_cast<pointer>(new char[sz * sizeof(value_type)]);
    }

};

class ExceptionSafetyTest : public testing::Test {
public:
    void SetUp() override {
        SomeObj::CopiesCount = 0;
        SomeObj::DestructorCalled = 0;

        TestAllocator<SomeObj>::AllocationCount = 0;
        TestAllocator<SomeObj>::ElementsAllocated = 0;

        TestAllocator<NodeTag>::AllocationCount = 0;
        TestAllocator<NodeTag>::ElementsAllocated = 0;

        TestAllocator<SomeObj>::DeallocationCount = 0;
        TestAllocator<SomeObj>::ElementsDeallocated = 0;

        TestAllocator<NodeTag>::DeallocationCount = 0;
        TestAllocator<NodeTag>::ElementsDeallocated = 0;
    }

};

TEST_F(ExceptionSafetyTest, MyfailesAtConstruct) {
    std::list<SomeObj> std_list;
    for (int i = 0; i < 2; ++i) {
        std_list.push_back(SomeObj{});
    }
    SomeObj::DestructorCalled = 0;

    TestAllocator<SomeObj> allocator;
    using unrolled_list_type = unrolled_list<SomeObj, 16, TestAllocator<SomeObj>>;

    ASSERT_NO_THROW(
        unrolled_list_type ul(std_list.begin(), std_list.end(), allocator)
    );

    ASSERT_EQ(SomeObj::DestructorCalled, 2);

    ASSERT_EQ(TestAllocator<NodeTag>::AllocationCount, TestAllocator<NodeTag>::DeallocationCount);
    ASSERT_EQ(TestAllocator<NodeTag>::ElementsAllocated, TestAllocator<NodeTag>::ElementsDeallocated);
}

TEST(UnrolledLinkedList, EmplaceBack) {
    std::list<int> std_list;
    unrolled_list<int> unrolled_list;

    for (int i = 0; i < 1000; ++i) {
        std_list.emplace_back(i);
        unrolled_list.emplace_back(i);
    }

    ASSERT_THAT(unrolled_list, ::testing::ElementsAreArray(std_list));
}

TEST(UnrolledLinkedList, EmplaceFront) {
    std::list<int> std_list;
    unrolled_list<int> unrolled_list;

    for (int i = 0; i < 1000; ++i) {
        std_list.emplace_front(i);
        unrolled_list.emplace_front(i);
    }

    ASSERT_THAT(unrolled_list, ::testing::ElementsAreArray(std_list));
}




