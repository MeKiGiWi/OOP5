#ifndef MEMORY_RESOURCE_HPP
#define MEMORY_RESOURCE_HPP

#include <cstddef>
#include <memory_resource>
#include <vector>

class FixedBlockMemoryResource : public std::pmr::memory_resource {
   private:
    struct BlockInfo {
        void* ptr;
        std::size_t size;
        bool is_free;

        BlockInfo(void* p, std::size_t s) : ptr(p), size(s), is_free(true) {}
    };

    char* memory_block_;
    std::size_t block_size_;
    std::vector<BlockInfo> blocks_;
    std::size_t block_count_;

   public:
    FixedBlockMemoryResource(std::size_t total_size, std::size_t block_count);
    ~FixedBlockMemoryResource() override;
    void* do_allocate(std::size_t bytes, std::size_t alignment) override;
    void do_deallocate(void* ptr, std::size_t bytes,
                       std::size_t alignment) noexcept override;
    bool do_is_equal(
        const std::pmr::memory_resource& other) const noexcept override;
    const std::vector<BlockInfo>& get_blocks() const;
    std::size_t get_free_blocks_count() const;
    std::size_t get_used_blocks_count() const;
};

#endif  // MEMORY_RESOURCE_HPP