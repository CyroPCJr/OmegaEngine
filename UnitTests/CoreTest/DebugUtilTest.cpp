#include "pch.h"
#include <gtest/gtest.h>
#include <Core/Inc/DebugUtil.h>

#include <fstream>
#include <iterator>

using namespace Omega::Core;

namespace CoreTest
{
	namespace
	{
		std::string ReadFile(const std::filesystem::path& path)
		{
			std::ifstream file(path);
			return { std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>() };
		}
	}

	// These tests also run in Release, where LOG used to do nothing

	TEST(DebugUtilTest, LogWorksInEveryBuild)
	{
		std::string messages;
		const EventHandlerId id = OnDebugLog += [&messages](const std::string& message) { messages += message; };
		LOG("DebugUtilTest -- %d of %s", 3, "five");
		OnDebugLog -= id;
		LOG("DebugUtilTest -- nobody listens");

		EXPECT_TRUE(messages.starts_with("["));
		EXPECT_TRUE(messages.ends_with("]: DebugUtilTest -- 3 of five\n")) << messages;
	}

	TEST(DebugUtilTest, LogFileHasTheMessagesWhileItIsOpen)
	{
		const auto path = std::filesystem::temp_directory_path() / "OmegaDebugUtilTest.log";
		LOG("before");
		ASSERT_TRUE(OpenLogFile(path));
		LOG("first");
		// Already in the file, so a crash would not lose it
		EXPECT_NE(ReadFile(path).find("first\n"), std::string::npos);
		LOG("second");
		CloseLogFile();
		LOG("after");

		const std::string content = ReadFile(path);
		EXPECT_EQ(content.find("before"), std::string::npos);
		EXPECT_LT(content.find("first\n"), content.find("second\n"));
		EXPECT_NE(content.find("second\n"), std::string::npos);
		EXPECT_EQ(content.find("after"), std::string::npos);

		// Opening it again starts a new log
		ASSERT_TRUE(OpenLogFile(path));
		CloseLogFile();
		EXPECT_TRUE(ReadFile(path).empty());
		std::filesystem::remove(path);
	}

	TEST(DebugUtilTest, LogFileInAMissingFolderFails)
	{
		EXPECT_FALSE(OpenLogFile(std::filesystem::temp_directory_path() / "OmegaMissingFolder" / "test.log"));
		LOG("DebugUtilTest -- still works without the file");
	}
}
