//
// Created by Timothy Coelho on 6/27/24.
//

#ifndef LIBRARY_OF_ALEXANDRIA_CPP_LFQ_H
#define LIBRARY_OF_ALEXANDRIA_CPP_LFQ_H
#include <iostream>
#include <string>
#include <vector>
#include <pthread.h>
#include <atomic>

#include "util.h"

//One writer thread and one reader thread only.
//Equal indices mean empty or full, so num_elements_ is what tells them apart.
template<typename T>
class LFQueue final
{
private:
	std::vector<T> store_;
	std::atomic<size_t> next_write_index_ = {0};
	std::atomic<size_t> next_read_index_ = {0};
	std::atomic<size_t> num_elements_ = {0};

public:
	LFQueue(size_t num_elems) : store_(num_elems, T())
	{
	}

	LFQueue() = delete;
	LFQueue(const LFQueue&) = delete;
	LFQueue(const LFQueue&&) = delete;
	LFQueue& operator=(const LFQueue&) = delete;
	LFQueue& operator=(const LFQueue&&) = delete;

	//nullptr when full: the writer has to wait for the reader
	T* get_next_write_loc() noexcept
	{
		if (num_elements_ == store_.size())
		{
			return nullptr;
		}

		return &store_[next_write_index_];
	}

	void update_write_idx() noexcept
	{
		if (num_elements_ == store_.size()) //Checked first, so the message is only built on failure
		{
			ASSERT(false, "Wrote to a full queue");
		}
		next_write_index_ = (next_write_index_ + 1) % store_.size();
		num_elements_++; //Last, so the reader only sees the element once it is written
	}

	//nullptr when empty
	const T* get_next_to_read() const noexcept
	{
		if (num_elements_ == 0)
		{
			return nullptr;
		}

		return &store_[next_read_index_];
	}

	void update_read_idx() noexcept
	{
		if (num_elements_ == 0) //Checked first, so the message is only built on failure
		{
			char thread_name[64];
			pthread_getname_np(pthread_self(), thread_name, sizeof(thread_name));
			ASSERT(false, "Read an invalid element in: " + std::string(thread_name));
		}
		next_read_index_ = (next_read_index_ + 1) % store_.size();
		num_elements_--; //Last, so the writer only reuses the slot once it is read
	}

	size_t size() const noexcept
	{
		return num_elements_.load();
	}
};

#endif //LIBRARY_OF_ALEXANDRIA_CPP_LFQ_H
