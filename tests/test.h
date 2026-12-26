#pragma once
// Minimal test runner: TEST(name) { CHECK(cond); }, then main() returns run_all().
#include <cmath>
#include <cstdio>
#include <vector>

struct TestCase
{
	const char* name;
	void (*fn)();
};

inline std::vector<TestCase>& test_registry()
{
	static std::vector<TestCase> tests;
	return tests;
}

inline int& test_failures()
{
	static int failures = 0;
	return failures;
}

#define TEST(name)                                                                     \
	static void name();                                                                \
	static const bool name##_registered = (test_registry().push_back({#name, name}), true); \
	static void name()

// Stops the current test at the first failed check.
#define CHECK(cond)                                                                    \
	do                                                                                 \
	{                                                                                  \
		if (!(cond))                                                                   \
		{                                                                              \
			std::printf("  FAILED %s:%d  %s\n", __FILE__, __LINE__, #cond);           \
			++test_failures();                                                         \
			return;                                                                    \
		}                                                                              \
	} while (false)

inline bool near(double a, double b, double tolerance = 1e-9)
{
	return std::abs(a - b) <= tolerance;
}

inline int run_all()
{
	int failed_tests = 0;
	for (const TestCase& t : test_registry())
	{
		const int before = test_failures();
		t.fn();
		const bool ok = test_failures() == before;
		failed_tests += !ok;
		std::printf("%s %s\n", ok ? "[ ok ]" : "[FAIL]", t.name);
	}
	std::printf("%d of %zu tests failed\n", failed_tests, test_registry().size());
	return failed_tests == 0 ? 0 : 1;
}
