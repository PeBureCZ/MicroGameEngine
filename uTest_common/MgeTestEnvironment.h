#pragma once
// Helpers for the shared test environment (uTest_common/MgeTestEnvironment.cpp).

#include <cstddef>
#include <thread>

namespace mgeTest
{
	/**@brief Expects at least one engine _ASSERT to fail on this thread while the object is alive.
	Inside the scope a failing _ASSERT is counted instead of failing the test.
	When the scope ends without any _ASSERT, the test fails.
	@note Debug only: _ASSERT is compiled out in Release, so there the check is skipped.
	@note Asserts from other threads still fail the test.

	Usage:
	@code
	{
		mgeTest::ExpectAssert expectAssert;
		EXPECT_EQ(actor.editComponent(missingType), nullptr);
	}
	@endcode
	or the one-statement form EXPECT_MGE_ASSERT(statement);*/
	class ExpectAssert
	{
	public:
		ExpectAssert();
		~ExpectAssert();

		ExpectAssert(const ExpectAssert&) = delete;
		ExpectAssert& operator=(const ExpectAssert&) = delete;

		/**number of _ASSERT failures caught so far in this scope*/
		[[nodiscard]] size_t getCaughtCount() const noexcept;

	private:
		ExpectAssert* m_previous = nullptr; //scopes can be nested
		size_t m_caughtCount = 0;

		friend bool catchExpectedAssert() noexcept;
	};

	/**true when asserts are compiled in (Debug), so ExpectAssert really checks something*/
	[[nodiscard]] constexpr bool assertsEnabled() noexcept
	{
#ifdef _DEBUG
		return true;
#else
		return false;
#endif
	}
}

/**runs the statement and expects it to trigger at least one engine _ASSERT (Debug only)*/
#define EXPECT_MGE_ASSERT(statement) \
	do { ::mgeTest::ExpectAssert mgeExpectAssert_; statement; } while (false)
