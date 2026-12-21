#include "gtest/gtest.h"

#include <cmath>
#include <limits>
#include <thread>

#include "GlobalFunctions.h"

using Mge::DecimalSeparator;

// ---------- executable location ----------

TEST(ExecutablePath, folderContainsTheExe)
{
	const auto folder = Mge::getExecutableLocation();
	const auto exe = Mge::getExecutableLocation(true);

	//compare as wstring: gtest 1.8.1 cannot print std::filesystem::path
	ASSERT_FALSE(exe.empty());
	EXPECT_EQ(exe.parent_path().wstring(), folder.wstring());
	EXPECT_EQ(exe.extension().wstring(), L".exe");
	EXPECT_TRUE(std::filesystem::exists(exe));
}

TEST(ExecutablePath, stringVariantsMatchPath)
{
	EXPECT_EQ(Mge::getWExecutablePath(true), Mge::getExecutableLocation(true).native());
	EXPECT_EQ(Mge::fromUTF8(Mge::getExecutablePath(true)), Mge::getWExecutablePath(true));
}

// ---------- main thread ----------

TEST(MainThread, testThreadIsMain)
{
	//set once by uTest_common/MgeTestEnvironment.cpp
	EXPECT_TRUE(Mge::mainThreadIsSet());
	EXPECT_TRUE(Mge::isMainThread());
}

TEST(MainThread, otherThreadIsNotMain)
{
	bool isMain = true;
	std::thread worker([&isMain] { isMain = Mge::isMainThread(); });
	worker.join();
	EXPECT_FALSE(isMain);
}

// ---------- UTF-8 ----------

TEST(Utf8, emptyStrings)
{
	EXPECT_EQ(Mge::toUTF8(L""), "");
	EXPECT_EQ(Mge::fromUTF8(""), L"");
}

TEST(Utf8, asciiAndNonAsciiRoundTrip)
{
	const std::wstring text = L"Hello Český € \U0001F600"; //Czech letters, euro sign, emoji (surrogate pair)
	const std::string utf8 = Mge::toUTF8(text);
	EXPECT_EQ(Mge::fromUTF8(utf8), text);
}

TEST(Utf8, knownEncoding)
{
	EXPECT_EQ(Mge::toUTF8(L"é"), "\xC3\xA9");
	EXPECT_EQ(Mge::toUTF8(L"€"), "\xE2\x82\xAC");
	EXPECT_EQ(Mge::fromUTF8("\xC3\xA9"), L"é");
}

// ---------- Z position ----------

TEST(ZPosition, additionModes)
{
	const int64_t original = Mge::getDefaultZPosition();

	Mge::setDefaultZPosition(500);
	EXPECT_EQ(Mge::getDefaultZPosition(), 500);
	EXPECT_EQ(Mge::getDefaultZPosition(Mge::ZPositionAdditionMode::Text), 600);
	EXPECT_EQ(Mge::getDefaultZPosition(Mge::ZPositionAdditionMode::Decrease), 400);

	Mge::setDefaultZPosition(original);
	EXPECT_EQ(Mge::getDefaultZPosition(), original);
}

// ---------- formatNumber ----------

TEST(FormatNumber, removesTrailingZeros)
{
	EXPECT_EQ(Mge::formatNumber(1.5, DecimalSeparator::Dot), "1.5");
	EXPECT_EQ(Mge::formatNumber(2.0, DecimalSeparator::Dot), "2");
	EXPECT_EQ(Mge::formatNumber(100.0, DecimalSeparator::Dot), "100"); //zeros of the integer part stay
	EXPECT_EQ(Mge::formatNumber(0.0, DecimalSeparator::Dot), "0");
}

TEST(FormatNumber, roundsToMaxDecimals)
{
	EXPECT_EQ(Mge::formatNumber(3.14159, DecimalSeparator::Dot), "3.1416"); //default 4 decimals
	EXPECT_EQ(Mge::formatNumber(3.14159, DecimalSeparator::Dot, 2), "3.14");
	EXPECT_EQ(Mge::formatNumber(2.71828, DecimalSeparator::Dot, 0), "3");
}

TEST(FormatNumber, commaSeparator)
{
	EXPECT_EQ(Mge::formatNumber(-12.25, DecimalSeparator::Comma), "-12,25");
	EXPECT_EQ(Mge::formatNumber(7.0, DecimalSeparator::Comma), "7");
}

TEST(FormatNumber, nonFiniteValues)
{
	EXPECT_EQ(Mge::formatNumber(std::numeric_limits<double>::quiet_NaN(), DecimalSeparator::Dot), "nan");
	EXPECT_EQ(Mge::formatNumber(std::numeric_limits<double>::infinity(), DecimalSeparator::Dot), "inf");
	EXPECT_EQ(Mge::formatNumber(-std::numeric_limits<double>::infinity(), DecimalSeparator::Dot), "-inf");
}

// ---------- fromStringToDouble ----------

TEST(StringToDouble, parsesWithAllowedSeparator)
{
	EXPECT_DOUBLE_EQ(Mge::fromStringToDouble("12.5", DecimalSeparator::Dot), 12.5);
	EXPECT_DOUBLE_EQ(Mge::fromStringToDouble("12,5", DecimalSeparator::Comma), 12.5);
	EXPECT_DOUBLE_EQ(Mge::fromStringToDouble("12,5", DecimalSeparator::DotAndComma), 12.5);
	EXPECT_DOUBLE_EQ(Mge::fromStringToDouble("-3.25", DecimalSeparator::DotAndComma), -3.25);
	EXPECT_DOUBLE_EQ(Mge::fromStringToDouble("42", DecimalSeparator::Dot), 42.0);
}

TEST(StringToDouble, rejectsWrongSeparator)
{
	EXPECT_DOUBLE_EQ(Mge::fromStringToDouble("12,5", DecimalSeparator::Dot), 0.0);
	EXPECT_DOUBLE_EQ(Mge::fromStringToDouble("12.5", DecimalSeparator::Comma), 0.0);
}

TEST(StringToDouble, rejectsInvalidText)
{
	EXPECT_DOUBLE_EQ(Mge::fromStringToDouble("", DecimalSeparator::Dot), 0.0);
	EXPECT_DOUBLE_EQ(Mge::fromStringToDouble("abc", DecimalSeparator::Dot), 0.0);
	EXPECT_DOUBLE_EQ(Mge::fromStringToDouble("1.2.3", DecimalSeparator::Dot), 0.0);
	EXPECT_DOUBLE_EQ(Mge::fromStringToDouble("1.2,3", DecimalSeparator::DotAndComma), 0.0);
	EXPECT_DOUBLE_EQ(Mge::fromStringToDouble("12x", DecimalSeparator::Dot), 0.0);
}

TEST(StringToDouble, roundTripWithFormatNumber)
{
	for (const double value : { 0.5, -17.125, 1234.0, 0.0001 })
	{
		EXPECT_DOUBLE_EQ(Mge::fromStringToDouble(Mge::formatNumber(value, DecimalSeparator::Comma), DecimalSeparator::Comma), value);
		EXPECT_DOUBLE_EQ(Mge::fromStringToDouble(Mge::formatNumber(value, DecimalSeparator::Dot), DecimalSeparator::Dot), value);
	}
}

// ---------- isControlCharacter ----------

TEST(ControlCharacter, controlCharactersAreDetected)
{
	EXPECT_TRUE(Mge::isControlCharacter(""));
	EXPECT_TRUE(Mge::isControlCharacter("\b"));
	EXPECT_TRUE(Mge::isControlCharacter("\t"));
	EXPECT_TRUE(Mge::isControlCharacter("\r"));
	EXPECT_TRUE(Mge::isControlCharacter("\x1B")); //Esc
	EXPECT_TRUE(Mge::isControlCharacter("\x7F")); //DEL
	EXPECT_TRUE(Mge::isControlCharacter(std::string_view("\0", 1)));
}

TEST(ControlCharacter, printableCharactersAreNotControl)
{
	EXPECT_FALSE(Mge::isControlCharacter(" "));
	EXPECT_FALSE(Mge::isControlCharacter("a"));
	EXPECT_FALSE(Mge::isControlCharacter("~"));
	EXPECT_FALSE(Mge::isControlCharacter("\xC3\xA9")); //UTF-8 "e acute"
}
