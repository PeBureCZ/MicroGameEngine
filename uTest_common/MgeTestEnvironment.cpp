// Shared setup compiled into every uTest_* project.
// - marks the test thread as the engine main thread (MAIN_THREAD_GUARD)
// - turns a failing _ASSERT into a gtest failure instead of a blocking debug dialog
// - mgeTest::ExpectAssert lets a test expect an _ASSERT (see MgeTestEnvironment.h)

#include "MgeTestEnvironment.h"

#include "gtest/gtest.h"

#include <crtdbg.h>

#include "GlobalFunctions.h"

namespace mgeTest
{
	namespace
	{
		thread_local ExpectAssert* t_activeExpectation = nullptr; //innermost ExpectAssert scope of this thread
	}

	/**counts the assert in the active ExpectAssert scope of this thread, false = no scope (unexpected assert)*/
	bool catchExpectedAssert() noexcept
	{
		if (!t_activeExpectation)
			return false;
		++t_activeExpectation->m_caughtCount;
		return true;
	}

	ExpectAssert::ExpectAssert()
		: m_previous(t_activeExpectation)
	{
		t_activeExpectation = this;
	}

	ExpectAssert::~ExpectAssert()
	{
		t_activeExpectation = m_previous;
		if (assertsEnabled() && m_caughtCount == 0)
			ADD_FAILURE() << "expected an _ASSERT to fail, but none did";
	}

	size_t ExpectAssert::getCaughtCount() const noexcept
	{
		return m_caughtCount;
	}
}

namespace
{
#ifdef _DEBUG
	int __cdecl assertReportHook(int reportType, char* message, int* returnValue)
	{
		if (reportType != _CRT_ASSERT)
			return FALSE; //warnings / errors keep the default CRT handling

		if (!mgeTest::catchExpectedAssert())
			ADD_FAILURE() << "_ASSERT failed: " << (message ? message : "");

		if (returnValue)
			*returnValue = 0; //do not break into the debugger
		return TRUE;          //handled, no dialog
	}
#endif

	struct MgeTestEnvironment
	{
		MgeTestEnvironment()
		{
			//static initialization runs on the main thread before gtest_main's main()
			mgeCore::setThisThreadAsMain();
#ifdef _DEBUG
			_CrtSetReportHook2(_CRT_RPTHOOK_INSTALL, assertReportHook);
#endif
		}
	};

	const MgeTestEnvironment g_mgeTestEnvironment;
}
