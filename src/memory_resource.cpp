#include "../include/memory_resource.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>

FixedBlockMemoryResource::FixedBlockMemoryResource(std::size_t total_size,
                                                   std::size_t block_count)
    : block_size_(block_count > 0 ? total_size / block_count : 0),
      block_count_(block_count) {
    if (total_size == 0 || block_count == 0) {
        throw std::invalid_argument(
            "Total size and block count must be greater than 0");
    }

    memory_block_ = new char[total_size];
    for (std::size_t i = 0; i < block_count_; ++i) {
        void* block_ptr = memory_block_ + i * block_size_;
        blocks_.emplace_back(block_ptr, block_size_);
    }
}

FixedBlockMemoryResource::~FixedBlockMemoryResource() {
    delete[] memory_block_;
}

void* FixedBlockMemoryResource::do_allocate(std::size_t bytes,
                                            std::size_t alignment) {
    if (bytes > block_size_) {
        throw std::bad_alloc();
    }

    for (auto& block : blocks_) {
        if (block.is_free && block.size >= bytes) {
            uintptr_t addr = reinterpret_cast<uintptr_t>(block.ptr);
            uintptr_t aligned_addr = (addr + alignment - 1) & ~(alignment - 1);
            if (aligned_addr + bytes <= addr + block.size) {
                block.is_free = false;
                return reinterpret_cast<void*>(aligned_addr);
            }
        }
    }

    throw std::bad_alloc();
}

void FixedBlockMemoryResource::do_deallocate(void* ptr, std::size_t bytes,
                                             std::size_t alignment) noexcept {
    for (auto& block : blocks_) {
        char* block_start = static_cast<char*>(block.ptr);
        char* block_end = block_start + block.size;
        char* ptr_char = static_cast<char*>(ptr);

        if (ptr_char >= block_start && ptr_char < block_end) {
            block.is_free = true;
            return;
        }
    }
}

bool FixedBlockMemoryResource::do_is_equal(
    const std::pmr::memory_resource& other) const noexcept {
    return this == &other;
}

const std::vector<FixedBlockMemoryResource::BlockInfo>&
FixedBlockMemoryResource::get_blocks() const {
    return blocks_;
}

std::size_t FixedBlockMemoryResource::get_free_blocks_count() const {
    return std::count_if(blocks_.begin(), blocks_.end(),
                         [](const BlockInfo& block) { return block.is_free; });
}

std::size_t FixedBlockMemoryResource::get_used_blocks_count() const {
    return block_count_ - get_free_blocks_count();
}