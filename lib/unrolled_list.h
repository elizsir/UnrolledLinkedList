#pragma once
#include <memory>
#include <iostream>

template<typename T, size_t NodeMaxSize = 10, typename Allocator = std::allocator<T>>
class unrolled_list {
private:
    struct MiniNode {
        T value;
        std::shared_ptr<MiniNode> next;
        std::weak_ptr<MiniNode> prev;

        template<typename U>
        MiniNode(U&& val) : value(std::forward<U>(val)), next(nullptr) {}
    };

    struct Node {
        std::shared_ptr<MiniNode> first_node;
        std::shared_ptr<MiniNode> last_node;
        size_t size;
        size_t max_size;
        std::weak_ptr<Node> pred;
        std::shared_ptr<Node> next;

        Node(size_t max_size) : size(0), max_size(max_size), first_node(nullptr), last_node(nullptr) {}
    };
public:

    using value_type = T;
    using const_reference = const T&;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference = T&;
    using allocator_type = Allocator;

    using allocator_traits = std::allocator_traits<Allocator>;
    using node_allocator_type = typename allocator_traits::template rebind_alloc<Node>;


    class Iterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = T*;
        using reference = T&;

        Iterator(std::shared_ptr<Node> node = nullptr, std::shared_ptr<MiniNode> mini_node = nullptr)
            : current_node(node), current_mini_node(mini_node) {}

        T& operator*() {
            return current_mini_node->value;
        }

        T* operator->() { 
            return &current_mini_node->value;
        }


        const_reference operator*() const {
            return current_mini_node->value;
        }

        Iterator& operator++() {
            if (current_mini_node->next) {
                current_mini_node = current_mini_node->next;
            } else {
                current_node = current_node->next;
                if (current_node) {
                    current_mini_node = current_node->first_node;
                } else {
                    current_mini_node = nullptr;
                }
            }
            return *this;
        }

        Iterator& operator--() {
            if (current_mini_node->prev.lock()) {
                current_mini_node = current_mini_node->prev.lock();
            } else {
                current_node = current_node->pred.lock();
                if (current_node) {
                    current_mini_node = current_node->last_node;
                } else {
                    current_mini_node = nullptr;
                }
            }
            return *this;
        }

        bool operator!=(const Iterator& other) const {
            return current_node != other.current_node || current_mini_node != other.current_mini_node;
        }

        bool operator==(const Iterator& other) const {
            return current_node == other.current_node && current_mini_node == other.current_mini_node;
        }

        std::shared_ptr<Node> get_current_node() const {
            return current_node;
        }

        std::shared_ptr<MiniNode> get_current_mini_node() const {
            return current_mini_node;
        }

        Node* get_first_node(){
            return first_node;
        }

        Node* get_last_node(){
            return last_node;
        }
    private:
        std::shared_ptr<Node> current_node;
        std::shared_ptr<MiniNode> current_mini_node;
    };

    using iterator = Iterator;
    using const_iterator = const Iterator;
    using reverse_iterator = Iterator;
    using const_reverse_iterator = const Iterator;

    unrolled_list(size_type count, const T& value) {
        for (size_type i = 0; i < count; ++i) {
            push_back(value);
        }
    }

    unrolled_list(const Allocator& allocator) : max_size_node(NodeMaxSize), current_size(0), allocator(allocator) {
        first_node = std::make_shared<Node>(max_size_node);
        last_node = first_node;
    }

    unrolled_list(unrolled_list&& other, const Allocator& alloc): allocator(alloc){
        first_node = std::move(other.get_first_node()); 
        last_node = std::move(other.get_last_node()); 
        size = other.get_size();
        Node node = first_node->next;
        while (node){
            *this.push_back(node);
        }
        other.size = 0;
        other.total_elements = 0;
        other.head = nullptr;
        other.tail = nullptr;
    }

    unrolled_list(std::initializer_list<T> init) {
        for (const T& val : init) {
            push_back(val);
        }
    }

    template<typename InputIterator>
    unrolled_list(InputIterator first, InputIterator last, const Allocator& alloc = Allocator())
        : allocator(alloc), max_size_node(NodeMaxSize), first_node(nullptr), last_node(nullptr), current_size(0){
            try {
                for (; first != last; ++first) {
                    push_back(*first);
                }
            } catch (const std::exception& e) { 
                clear();
                throw;
            }
    }

    unrolled_list(){
        this->max_size_node = 10;
        this->current_size = 0;
        this->last_node = nullptr;
        this->first_node = nullptr;
    }

    template<typename U>
    void push_back(U&& object) {
        if (current_size == 0 || last_node->size == max_size_node) {
            add_node_back();
        }

        std::shared_ptr<MiniNode> new_mini_node = std::make_shared<MiniNode>(object);
        if (last_node->last_node) {
            last_node->last_node->next = new_mini_node;
            new_mini_node->prev = last_node->last_node;
        } else {
            last_node->first_node = new_mini_node;
        }
        last_node->last_node = new_mini_node;
        last_node->size++;
        current_size++;
    }

    template<typename U>
    void push_front(U&& object) {
            if (current_size == 0 || first_node->size == max_size_node) {
                add_node_front();
            }
            std::shared_ptr<MiniNode> new_mini_node = std::make_shared<MiniNode>(object);
            if (first_node->first_node) {
                first_node->first_node->prev = new_mini_node;
                new_mini_node->next = first_node->first_node;
            } else {
                first_node->last_node = new_mini_node;
            }
            first_node->first_node = new_mini_node;
            first_node->size++;
            current_size++;
    }

    template<typename U>
    void emplace_back(U&& object) {
        if (current_size == 0 || last_node->size == max_size_node) {
            add_node_back();
        }

        std::shared_ptr<MiniNode> new_mini_node = std::make_shared<MiniNode>(std::forward<U>(object));
        if (last_node->last_node) {
            last_node->last_node->next = new_mini_node;
            new_mini_node->prev = last_node->last_node;
        } else {
            last_node->first_node = new_mini_node;
        }
        last_node->last_node = new_mini_node;
        last_node->size++;
        current_size++;
    }

    template<typename U>
    void emplace_front(U&& object) {
            if (current_size == 0 || first_node->size == max_size_node) {
                add_node_front();
            }
            std::shared_ptr<MiniNode> new_mini_node = std::make_shared<MiniNode>(std::forward<U>(object));
            if (first_node->first_node) {
                first_node->first_node->prev = new_mini_node;
                new_mini_node->next = first_node->first_node;
            } else {
                first_node->last_node = new_mini_node;
            }
            first_node->first_node = new_mini_node;
            first_node->size++;
            current_size++;
    }


    void pop_back() noexcept{
        if (!last_node) return;
    
        if (last_node->size == 1) {
            std::shared_ptr<Node> pred_node = last_node->pred.lock();
            std::shared_ptr<MiniNode> mini_node = last_node->last_node;
            mini_node.reset();
            if (pred_node) {
                pred_node->next.reset();
            }
            last_node.reset();
            last_node = pred_node;
            current_size--;

        } else {
            std::shared_ptr<MiniNode> mini_node = last_node->last_node;
            last_node->last_node = mini_node->prev.lock();
            if (last_node->last_node) {
                last_node->last_node->next.reset();
            }
            mini_node.reset();
            last_node->size--;
            current_size--;
        }
    }

    void pop_front() noexcept{
        if (!first_node) return;
    
        if (first_node->size == 1) {
            std::shared_ptr<Node> next_node = first_node->next;
            std::shared_ptr<MiniNode> mini_node = first_node->first_node;
            mini_node.reset();
            if (next_node) {
                next_node->pred.reset();
            }
            first_node.reset();
            first_node = next_node;
            current_size--;
    
        } else {
            std::shared_ptr<MiniNode> mini_node = first_node->first_node;
            first_node->first_node = mini_node->next;
            if (first_node->first_node) {
                first_node->first_node->prev.reset();
            }
            mini_node.reset();
            first_node->size--;
            current_size--;
        }
    }
    

    bool empty() const {
        return (current_size == 0);
    }

    size_t size(){
        return current_size;
    }

    iterator begin() {
        return iterator(first_node, first_node ? first_node->first_node : nullptr);
    }

    iterator end() {
        return iterator(nullptr, nullptr);
    }

    const_iterator begin() const {
        return iterator(first_node, first_node ? first_node->first_node : nullptr);
    }

    const_iterator end() const {
        return iterator(nullptr, nullptr);
    }

    const_iterator cbegin() const {
        return iterator(first_node, first_node ? first_node->first_node : nullptr);
    }

    const_iterator cend() const {
        return iterator(nullptr, nullptr);
    }

    reverse_iterator rbegin() {
        return reverse_iterator(last_node->last_node);
    }

    reverse_iterator rend() {
        return reverse_iterator(nullptr);
    }

    const reverse_iterator rbegin() const {
        return const_reverse_iterator(last_node);
    }

    const reverse_iterator rend() const {
        return const_reverse_iterator(nullptr);
    }

    const_reverse_iterator crbegin() const {
        return const_reverse_iterator(last_node);
    }

    const_reverse_iterator crend() const {
        return const_reverse_iterator(nullptr);
    }

    void print() const {
        std::cout << "[";
        std::shared_ptr<Node> current = first_node;
        while (current) {
            std::shared_ptr<MiniNode> mini_node = current->first_node;
            while (mini_node) {
                std::cout << mini_node->value;
                if (mini_node->next || current->next) {
                    std::cout << ", ";
                }
                mini_node = mini_node->next;
            }
            current = current->next;
        }
        std::cout << "]" << std::endl;
    }

    iterator insert(iterator pos, const T& value) {
        if (pos == end()) {
            push_back(value);
            return iterator(last_node, last_node->last_node);
        }
    
        std::shared_ptr<Node> current_node = pos.get_current_node();
        std::shared_ptr<MiniNode> current_mini_node = pos.get_current_mini_node();

        std::shared_ptr<MiniNode> new_mini_node = std::make_shared<MiniNode>(value);

        new_mini_node->next = current_mini_node;
        new_mini_node->prev = current_mini_node->prev;
    
        if (current_mini_node->prev.lock()) {
            current_mini_node->prev.lock()->next = new_mini_node;
        } else {
            current_node->first_node = new_mini_node;
        }
    
        current_mini_node->prev = new_mini_node;

        current_node->size++;
        current_size++;

        if (current_node->size > max_size_node) {
            split_node(current_node);
        }
    
        return iterator(current_node, new_mini_node);
    }

    iterator insert(iterator pos, int count, const T& value) {
        iterator last_inserted = pos;
        for (int i = 0; i < count; ++i) {
            last_inserted = insert(last_inserted, value);
            ++last_inserted;
        }
        return pos;
    }    
    
    void clear() noexcept{
        first_node = nullptr;
        last_node = nullptr;
        current_size = 0;
        first_node.reset();
    }
    

    iterator erase(iterator first, iterator last) noexcept{
        std::shared_ptr<Node> current_node = first.get_current_node();
        std::shared_ptr<MiniNode> current_mini_node = first.get_current_mini_node();
    
        while (first != last) {
            std::shared_ptr<MiniNode> next = current_mini_node->next;
    
            if (current_mini_node->prev.lock()) {
                current_mini_node->prev.lock()->next = next;
            } else {
                current_node->first_node = next;
            }
    
            if (next) {
                next->prev = current_mini_node->prev;
            } else {
                current_node->last_node = current_mini_node->prev.lock();
            }
    
            current_node->size--;
            current_size--;
    
            if (current_node->size == 0) {
                std::shared_ptr<Node> temp = current_node;
                current_node = current_node->next;
    
                if (temp->pred.lock()) {
                    temp->pred.lock()->next = current_node;
                } else {
                    first_node = current_node;
                }
    
                if (current_node) {
                    current_node->pred = temp->pred;
                } else {
                    last_node = temp->pred.lock();
                }
            }
    
            current_mini_node = next;
            first = iterator(current_node, current_mini_node);
        }
    
        return first;
    }
    
    iterator erase(iterator first) {
        erase(first, this->end());
    }

    bool operator==(const unrolled_list& other) const {
        if (max_size_node != other.max_size_node) {
            return false;
        }
    
        std::shared_ptr<Node> node = first_node;
        std::shared_ptr<Node> other_node = other.first_node;
        while (node) {
            if (node->size != other_node->size) {
                return false;
            }
            std::shared_ptr<MiniNode> mini_node = node->first_node;
            std::shared_ptr<MiniNode> other_mini_node = other_node->first_node;
            while (mini_node) {
                if (mini_node->value != other_mini_node->value) {
                    return false;
                }
                mini_node = mini_node->next;
                other_mini_node = other_mini_node->next;
            }
            node = node->next;
            other_node = other_node->next;
        }
        return true;
    }
    
    bool operator!=(const unrolled_list& other) const {
        return !(*this == other);
    }
    

    size_t max_size(){
        return max_size_node;
    }

    Allocator get_allocator(){
        return allocator;
    }

    const_reference front() const{
        return first_node->first_node->value;
    }

    reference front(){
        return first_node->first_node->value;
    }

    const_reference back() const{
        return last_node->last_node->value;
    }

    reference back(){
        return last_node->last_node->value;
    }

    T& operator[](size_t index) {
        size_t count = index;
        Node* current_node = first_node.get();
    
        while (count >= current_node->size) {
            count -= current_node->size;
            current_node = current_node->next.get();
        }

        MiniNode* current_mini_node = current_node->first_node.get();
        while (count > 0) {
            current_mini_node = current_mini_node->next.get();
            count--;
        }
    
        return current_mini_node->value;
    } 
    
    

private:
    size_t max_size_node;
    size_t current_size;
    std::shared_ptr<Node> last_node;
    std::shared_ptr<Node> first_node;
    Allocator allocator;

    void split_node(std::shared_ptr<Node> node) {
        std::shared_ptr<Node> new_node = std::make_shared<Node>(max_size_node);

        size_t half_size = node->size / 2;
        std::shared_ptr<MiniNode> mini_node = node->first_node;
        for (size_t i = 0; i < half_size - 1; ++i) {
            mini_node = mini_node->next;
        }
    
        new_node->first_node = mini_node->next;
        new_node->last_node = node->last_node;
        new_node->size = node->size - half_size;
    
        node->last_node = mini_node;
        node->size = half_size;
    
        mini_node->next.reset();
        if (new_node->first_node) {
            new_node->first_node->prev.reset();
        }

        new_node->next = node->next;
        if (node->next) {
            node->next->pred = new_node;
        }
        node->next = new_node;
        new_node->pred = node;
    
        if (node == last_node) {
            last_node = new_node;
        }
    }

    void add_node_back() {
        std::shared_ptr<Node> new_node = std::allocate_shared<Node>(node_allocator_type(allocator), max_size_node);
    
        if (first_node == nullptr) {
            first_node = new_node;
        } else {
            last_node->next = new_node;
            new_node->pred = last_node;
        }
        last_node = new_node;
    }
    
    void add_node_front() {
        std::shared_ptr<Node> new_node = std::allocate_shared<Node>(node_allocator_type(allocator), max_size_node);
    
        if (first_node == nullptr) {
            first_node = new_node;
            last_node = new_node;
        } else {
            first_node->pred = new_node;
            new_node->next = first_node;
            first_node = new_node;
        }
    }
};