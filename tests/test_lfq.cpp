#include <thread>

#include "LFQ.h"
#include "test.h"

static bool push(LFQueue<long>& q, const long value)
{
	long* slot = q.get_next_write_loc();
	if (slot == nullptr)
	{
		return false;
	}
	*slot = value;
	q.update_write_idx();
	return true;
}

TEST(starts_empty)
{
	LFQueue<long> q(4);
	CHECK(q.size() == 0);
	CHECK(q.get_next_to_read() == nullptr);
}

TEST(full_queue_is_readable)
{
	// Every slot is usable, and full no longer looks like empty.
	LFQueue<long> q(4);
	for (long i = 0; i < 4; ++i)
	{
		CHECK(push(q, i));
	}
	CHECK(q.size() == 4);
	CHECK(q.get_next_to_read() != nullptr);
	CHECK(*q.get_next_to_read() == 0);
}

TEST(full_queue_refuses_writes)
{
	LFQueue<long> q(4);
	for (long i = 0; i < 4; ++i)
	{
		push(q, i);
	}
	CHECK(!push(q, 99));
	for (long i = 0; i < 4; ++i)
	{
		CHECK(*q.get_next_to_read() == i);
		q.update_read_idx();
	}
	CHECK(q.get_next_to_read() == nullptr);
	CHECK(push(q, 4));
}

TEST(two_threads_keep_order_through_a_tiny_queue)
{
	// 4 slots, so it is full or empty most of the time.
	constexpr long n = 200'000;
	LFQueue<long> q(4);
	long wrong = 0;
	std::thread reader([&]
	{
		for (long i = 0; i < n;)
		{
			if (const long* p = q.get_next_to_read())
			{
				wrong += *p != i;
				q.update_read_idx();
				++i;
			}
			else
			{
				std::this_thread::yield();
			}
		}
	});
	for (long i = 0; i < n;)
	{
		if (push(q, i))
		{
			++i;
		}
		else
		{
			std::this_thread::yield();
		}
	}
	reader.join();
	CHECK(wrong == 0);
	CHECK(q.size() == 0);
}

int main()
{
	return run_all();
}
