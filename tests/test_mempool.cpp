#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "MemPool.h"
#include "test.h"

#if defined(__unix__) || defined(__APPLE__)
#include <sys/wait.h>
#include <unistd.h>
#define HAVE_FORK 1
#endif

// Counts live objects, to see that every constructor is matched by a destructor.
struct Counted
{
	static inline int live = 0;
	int value;

	explicit Counted(const int v) : value(v) { ++live; }
	~Counted() { --live; }
};

TEST(full_pool_holds_every_block)
{
	// The old pool exited the program on the 4th allocation of 4.
	MemPool<int> pool(4);
	std::set<int*> seen;
	for (int i = 0; i < 4; ++i)
	{
		int* p = pool.allocate(i);
		CHECK(p != nullptr);
		CHECK(*p == i);
		seen.insert(p);
	}
	CHECK(seen.size() == 4);
}

TEST(values_survive_other_allocations)
{
	MemPool<int> pool(8);
	std::vector<int*> ptrs;
	for (int i = 0; i < 8; ++i)
	{
		ptrs.push_back(pool.allocate(i * 10));
	}
	for (int i = 0; i < 8; ++i)
	{
		CHECK(*ptrs[i] == i * 10);
	}
}

TEST(freed_block_is_reused)
{
	MemPool<int> pool(2);
	int* a = pool.allocate(1);
	pool.allocate(2);
	pool.deallocate(a);
	int* c = pool.allocate(3); // the pool is full again, with a's block
	CHECK(c == a);
	CHECK(*c == 3);
}

TEST(fill_empty_fill_again)
{
	MemPool<int> pool(16);
	for (int round = 0; round < 3; ++round)
	{
		std::vector<int*> ptrs;
		for (int i = 0; i < 16; ++i)
		{
			ptrs.push_back(pool.allocate(i));
		}
		for (int* p : ptrs)
		{
			pool.deallocate(p);
		}
	}
	CHECK(true);
}

TEST(deallocate_runs_destructor)
{
	Counted::live = 0;
	MemPool<Counted> pool(3);
	Counted* a = pool.allocate(1);
	Counted* b = pool.allocate(2);
	CHECK(Counted::live == 2);
	pool.deallocate(a);
	CHECK(Counted::live == 1);
	pool.deallocate(b);
	CHECK(Counted::live == 0);
}

TEST(pool_constructs_nothing_up_front)
{
	// The old pool built a T in every block before any allocate.
	Counted::live = 0;
	MemPool<Counted> pool(100);
	CHECK(Counted::live == 0);
}

TEST(pool_destructor_cleans_up_leftovers)
{
	Counted::live = 0;
	{
		MemPool<Counted> pool(4);
		pool.allocate(1);
		pool.allocate(2);
	}
	CHECK(Counted::live == 0);
}

TEST(objects_that_own_memory)
{
	// Long enough to skip the small-string buffer, so it really allocates. Run with ASan to see leaks.
	MemPool<std::string> pool(2);
	std::string* s = pool.allocate(100, 'x');
	CHECK(s->size() == 100);
	pool.deallocate(s);
	pool.allocate("still here after the pool is destroyed, and freed with it");
}

TEST(blocks_respect_alignment)
{
	struct alignas(64) Wide
	{
		char bytes[64];
	};
	MemPool<Wide> pool(4);
	for (int i = 0; i < 4; ++i)
	{
		CHECK(reinterpret_cast<std::uintptr_t>(pool.allocate()) % 64 == 0);
	}
}

#ifdef HAVE_FORK
// Runs f in a child process and returns its exit code. ASSERT ends the process, so it cannot run here.
template<typename F>
static int exit_code_of(F f)
{
	std::fflush(stdout); // or the child prints our buffered output a second time
	const pid_t pid = fork();
	if (pid == 0)
	{
		std::freopen("/dev/null", "w", stderr);
		f();
		std::_Exit(0);
	}
	int status = 0;
	waitpid(pid, &status, 0);
	return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

TEST(allocating_past_full_stops_the_program)
{
	const int code = exit_code_of([] {
		MemPool<int> pool(4);
		for (int i = 0; i < 5; ++i)
		{
			pool.allocate(i);
		}
	});
	CHECK(code == EXIT_FAILURE);
}

TEST(four_of_four_does_not_stop_the_program)
{
	const int code = exit_code_of([] {
		MemPool<int> pool(4);
		for (int i = 0; i < 4; ++i)
		{
			pool.allocate(i);
		}
	});
	CHECK(code == 0);
}

TEST(double_free_is_caught)
{
	const int code = exit_code_of([] {
		MemPool<int> pool(2);
		int* p = pool.allocate(1);
		pool.deallocate(p);
		pool.deallocate(p);
	});
	CHECK(code == EXIT_FAILURE);
}
#endif

int main()
{
	return run_all();
}
