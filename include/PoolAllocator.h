#pragma once
#include <cstddef>
#include <memory>
#include <vector>
#include <new>
#include <stdexcept>
#include <limits>
#include <iostream>

template <typename T, std::size_t BlockSize = 10>
class PoolAllocator {
public:
    using value_type = T;
    using is_always_equal = std::true_type;
    template <typename U>
    struct rebind {
        using other = PoolAllocator<U, BlockSize>;
    };

private:
    struct Pool {
        struct FreeNode {
            FreeNode* next;
        };
        std::size_t total_bytes_allocated = 0;
        std::size_t total_bytes_deallocated = 0;

        FreeNode* freeList = nullptr;
        std::vector<void*> allocatedBlocks;

        Pool() = default;

        ~Pool() {
            std::cout << "Allocated memory: " << total_bytes_allocated << " bytes" << std::endl;
            std::cout << "Deallocated memory: " << total_bytes_deallocated << " bytes" << std::endl;
            for (void* block : allocatedBlocks) {
                ::operator delete(block);
            }
        }

        void* allocate(std::size_t n) {
            if (n == 0) return nullptr;

            if (n > std::numeric_limits<std::size_t>::max() / sizeof(T)) {
                throw std::bad_alloc();
            }

            if (n != 1) {
                std::size_t bytes = n * sizeof(T);
                void* p = ::operator new(bytes);
                allocatedBlocks.push_back(p);
                total_bytes_allocated += bytes;
                return p;
            }

            if (freeList == nullptr) {
                std::size_t allocSize = BlockSize * sizeof(T);
                void* newBlock = ::operator new(allocSize);
                allocatedBlocks.push_back(newBlock);
                total_bytes_allocated += allocSize;

                char* ptr = static_cast<char*>(newBlock);
                for (std::size_t i = 0; i < BlockSize; ++i) {
                    FreeNode* node = reinterpret_cast<FreeNode*>(ptr + i * sizeof(T));
                    node->next = freeList;
                    freeList = node;
                }
            }

            FreeNode* node = freeList;
            freeList = freeList->next;
            return node;
        }

        void deallocate(void* p, std::size_t n) {
            if (n != 1) {
                total_bytes_deallocated += n * sizeof(T);
                ::operator delete(p);
                return;
            }
            total_bytes_deallocated += sizeof(T);
            FreeNode* node = static_cast<FreeNode*>(p);
            node->next = freeList;
            freeList = node;
        }
    };

    std::shared_ptr<Pool> pool_;

public:
    PoolAllocator() : pool_(std::make_shared<Pool>()) {}

    template <typename U>
    PoolAllocator(const PoolAllocator<U, BlockSize>& other) noexcept : pool_(other.pool_) {}

    T* allocate(std::size_t n) {
        return static_cast<T*>(pool_->allocate(n));
    }

    void deallocate(T* p, std::size_t n) {
        pool_->deallocate(p, n);
    }
};