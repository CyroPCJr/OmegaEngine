#include <gtest/gtest.h>

#if defined(_MSC_VER) && defined(_DEBUG)
#include <crtdbg.h>
#include <cstdio>
#include <cstdlib>

namespace
{
	// The debug runtime reports heap corruption in a dialog, which hangs unattended runs.
	// Print the report and fail the test instead.
	int FailOnRuntimeError(int reportType, char* message, int*)
	{
		if (reportType != _CRT_ERROR)
		{
			return 0;
		}
		std::fputs(message, stderr);
		std::fflush(stderr);
		std::_Exit(EXIT_FAILURE);
	}
}
#endif

int main(int argc, char** argv)
{
#if defined(_MSC_VER) && defined(_DEBUG)
	_CrtSetReportHook(FailOnRuntimeError);
#endif
	testing::InitGoogleTest(&argc, argv);
	return RUN_ALL_TESTS();
}
