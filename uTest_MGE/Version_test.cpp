#include "gtest/gtest.h"

#include <string>
#include <vector>

#include "version.h"
#include "BaseApp.h" //public engine header must compile on its own

namespace
{
	/**splits "major.minor.patch"; empty result = invalid format*/
	std::vector<int> parseVersion(std::string_view text)
	{
		std::vector<int> parts;
		size_t start = 0;
		while (start <= text.size())
		{
			const size_t dot = (std::min)(text.find('.', start), text.size());
			const auto part = text.substr(start, dot - start);
			if (part.empty() || part.find_first_not_of("0123456789") != std::string_view::npos)
				return {};
			parts.push_back(std::stoi(std::string(part)));
			start = dot + 1;
		}
		return parts;
	}
}

TEST(Version, isSemanticVersion)
{
	const auto parts = parseVersion(mgeVersion::VERSION);
	ASSERT_EQ(parts.size(), 3u) << "version: " << mgeVersion::VERSION;
	for (const int part : parts)
		EXPECT_GE(part, 0);
}

TEST(Version, narrowAndWideVersionsMatch)
{
	const std::string narrow = mgeVersion::getVersion();
	const std::wstring wide = mgeVersion::getVersionW();
	EXPECT_EQ(narrow, std::string(mgeVersion::VERSION));
	EXPECT_EQ(wide, std::wstring(mgeVersion::VERSION_W));
	EXPECT_EQ(std::wstring(narrow.begin(), narrow.end()), wide); //ASCII only
}

TEST(Version, parserRejectsInvalidFormats)
{
	EXPECT_TRUE(parseVersion("").empty());
	EXPECT_TRUE(parseVersion("1..2").empty());
	EXPECT_TRUE(parseVersion("1.2.x").empty());
	EXPECT_EQ(parseVersion("10.20.30"), (std::vector<int>{ 10, 20, 30 }));
}
