//
// Created by Timothy Coelho on 6/27/24.
//

#ifndef LIBRARY_OF_ALEXANDRIA_CPP_MEMPOOL_H
#define LIBRARY_OF_ALEXANDRIA_CPP_MEMPOOL_H

#include <new>
#include <string>
#include <utility>
#include <vector>
#include "util.h"

template<typename T>
class MemPool final
{
private:
	//A free block stores a pointer to the next free block, so finding one is O(1) and needs no search.
	//A used block stores the T. The two never overlap in time, so they share the same bytes.
	union Block
	{
		Block* next_free_;
		alignas(T) unsigned char storage_[sizeof(T)];
	};

	std::vector<Block> store_;
	std::vector<bool> in_use_; //Only for the checks in deallocate and for cleanup
	Block* free_head_ = nullptr; //nullptr means the pool is full

	T* object_at(const size_t idx) noexcept
	{
		return std::launder(reinterpret_cast<T*>(store_[idx].storage_));
	}

public:
	//Preallocate the array, without constructing any T, and link every block into the free list
	explicit MemPool(size_t num_elements) : store_(num_elements), in_use_(num_elements, false)
	{
		for (size_t i = 0; i < num_elements; ++i)
		{
			store_[i].next_free_ = (i + 1 < num_elements) ? &store_[i + 1] : nullptr;
		}

		free_head_ = num_elements > 0 ? &store_[0] : nullptr;
	}

	//Objects still allocated when the pool goes away are destroyed, so what they own is freed
	~MemPool()
	{
		for (size_t i = 0; i < store_.size(); ++i)
		{
			if (in_use_[i])
			{
				object_at(i)->~T();
			}
		}
	}

	MemPool() = delete;
	MemPool(const MemPool&) = delete;
	MemPool(MemPool&&) = delete;
	MemPool& operator=(const MemPool&) = delete;
	MemPool& operator=(MemPool&&) = delete;

	template<typename... Args>
	T* allocate(Args&&... args) noexcept
	{
		ASSERT(free_head_ != nullptr, "Memory Pool out of Memory");

		Block* block = free_head_;
		free_head_ = block->next_free_; //Pop the head of the free list
		in_use_[block - store_.data()] = true;

		return new(block->storage_) T(std::forward<Args>(args)...); // placement new
	}

	void deallocate(const T* elem) noexcept
	{
		const auto elem_index = reinterpret_cast<const Block*>(elem) - store_.data();
		ASSERT(elem_index >= 0 && static_cast<size_t>(elem_index) < store_.size(), "Element being deallocated does not belong in this memory pool");
		ASSERT(in_use_[elem_index], "Expected in-use ObjectBlock at idx: " + std::to_string(elem_index));

		object_at(elem_index)->~T(); //Placement new needs a matching destructor call
		in_use_[elem_index] = false;

		Block* block = &store_[elem_index];
		block->next_free_ = free_head_; //Push onto the free list
		free_head_ = block;
	}
};
#endif //LIBRARY_OF_ALEXANDRIA_CPP_MEMPOOL_H
