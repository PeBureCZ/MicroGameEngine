#include "gtest/gtest.h"

#include <cmath>
#include <limits>
#include <thread>

#include "GlobalFunctions.h"

using mgeCore::DecimalSeparator;

// ---------- executable location ----------

TEST(ExecutablePath, folderContainsTheExe)
{
	const auto folder = mgeCore::getExecutableLocation();
	const auto exe = mgeCore::getExecutableLocation(true);

	//compare as wstring: gtest 1.8.1 cannot print std::filesystem::path
	ASSERT_FALSE(exe.empty());
	EXPECT_EQ(exe.parent_path().wstring(), folder.wstring());
	EXPECT_EQ(exe.extension().wstring(), L".exe");
	EXPECT_TRUE(std::filesystem::exists(exe));
}

TEST(ExecutablePath, stringVariantsMatchPath)
{
	EXPECT_EQ(mgeCore::getWExecutablePath(true), mgeCore::getExecutableLocation(true).native());
	EXPECT_EQ(mgeCore::fromUTF8(mgeCore::getExecutablePath(true)), mgeCore::getWExecutablePath(true));
}

// ---------- main thread ----------

TEST(MainThread, testThreadIsMain)
{
	//set once by uTest_common/MgeTestEnvironment.cpp
	EXPECT_TRUE(mgeCore::mainThreadIsSet());
	EXPECT_TRUE(mgeCore::isMainThread());
}

TEST(MainThread, otherThreadIsNotMain)
{
	bool isMain = true;
	std::thread worker([&isMain] { isMain = mgeCore::isMainThread(); });
	worker.join();
	EXPECT_FALSE(isMain);
}

// ---------- UTF-8 ----------

TEST(Utf8, emptyStrings)
{
	EXPECT_EQ(mgeCore::toUTF8(L""), "");
	EXPECT_EQ(mgeCore::fromUTF8(""), L"");
}

TEST(Utf8, asciiAndNonAsciiRoundTrip)
{
	const std::wstring text = L"Hello Český € \U0001F600"; //Czech letters, euro sign, emoji (surrogate pair)
	const std::string utf8 = mgeCore::toUTF8(text);
	EXPECT_EQ(mgeCore::fromUTF8(utf8), text);
}

TEST(Utf8, knownEncoding)
{
	EXPECT_EQ(mgeCore::toUTF8(L"é"), "\xC3\xA9");
	EXPECT_EQ(mgeCore::toUTF8(L"€"), "\xE2\x82\xAC");
	EXPECT_EQ(mgeCore::fromUTF8("\xC3\xA9"), L"é");
}

// ---------- Z position ----------

TEST(ZPosition, additionModes)
{
	const int64_t original = mgeCore::getDefaultZPosition();

	mgeCore::setDefaultZPosition(500);
	EXPECT_EQ(mgeCore::getDefaultZPosition(), 500);
	EXPECT_EQ(mgeCore::getDefaultZPosition(mgeCore::ZPositionAdditionMode::Text), 600);
	EXPECT_EQ(mgeCore::getDefaultZPosition(mgeCore::ZPositionAdditionMode::Decrease), 400);

	mgeCore::setDefaultZPosition(original);
	EXPECT_EQ(mgeCore::getDefaultZPosition(), original);
}

// ---------- formatNumber ----------

TEST(FormatNumber, removesTrailingZeros)
{
	EXPECT_EQ(mgeCore::formatNumber(1.5, DecimalSeparator::Dot), "1.5");
	EXPECT_EQ(mgeCore::formatNumber(2.0, DecimalSeparator::Dot), "2");
	EXPECT_EQ(mgeCore::formatNumber(100.0, DecimalSeparator::Dot), "100"); //zeros of the integer part stay
	EXPECT_EQ(mgeCore::formatNumber(0.0, DecimalSeparator::Dot), "0");
}

TEST(FormatNumber, roundsToMaxDecimals)
{
	EXPECT_EQ(mgeCore::formatNumber(3.14159, DecimalSeparator::Dot), "3.1416"); //default 4 decimals
	EXPECT_EQ(mgeCore::formatNumber(3.14159, DecimalSeparator::Dot, 2), "3.14");
	EXPECT_EQ(mgeCore::formatNumber(2.71828, DecimalSeparator::Dot, 0), "3");
}

TEST(FormatNumber, commaSeparator)
{
	EXPECT_EQ(mgeCore::formatNumber(-12.25, DecimalSeparator::Comma), "-12,25");
	EXPECT_EQ(mgeCore::formatNumber(7.0, DecimalSeparator::Comma), "7");
}

TEST(FormatNumber, nonFiniteValues)
{
	EXPECT_EQ(mgeCore::formatNumber(std::numeric_limits<double>::quiet_NaN(), DecimalSeparator::Dot), "nan");
	EXPECT_EQ(mgeCore::formatNumber(std::numeric_limits<double>::infinity(), DecimalSeparator::Dot), "inf");
	EXPECT_EQ(mgeCore::formatNumber(-std::numeric_limits<double>::infinity(), DecimalSeparator::Dot), "-inf");
}

// ---------- fromStringToDouble ----------

TEST(StringToDouble, parsesWithAllowedSeparator)
{
	EXPECT_DOUBLE_EQ(mgeCore::fromStringToDouble("12.5", DecimalSeparator::Dot), 12.5);
	EXPECT_DOUBLE_EQ(mgeCore::fromStringToDouble("12,5", DecimalSeparator::Comma), 12.5);
	EXPECT_DOUBLE_EQ(mgeCore::fromStringToDouble("12,5", DecimalSeparator::DotAndComma), 12.5);
	EXPECT_DOUBLE_EQ(mgeCore::fromStringToDouble("-3.25", DecimalSeparator::DotAndComma), -3.25);
	EXPECT_DOUBLE_EQ(mgeCore::fromStringToDouble("42", DecimalSeparator::Dot), 42.0);
}

TEST(StringToDouble, rejectsWrongSeparator)
{
	EXPECT_DOUBLE_EQ(mgeCore::fromStringToDouble("12,5", DecimalSeparator::Dot), 0.0);
	EXPECT_DOUBLE_EQ(mgeCore::fromStringToDouble("12.5", DecimalSeparator::Comma), 0.0);
}

TEST(StringToDouble, rejectsInvalidText)
{
	EXPECT_DOUBLE_EQ(mgeCore::fromStringToDouble("", DecimalSeparator::Dot), 0.0);
	EXPECT_DOUBLE_EQ(mgeCore::fromStringToDouble("abc", DecimalSeparator::Dot), 0.0);
	EXPECT_DOUBLE_EQ(mgeCore::fromStringToDouble("1.2.3", DecimalSeparator::Dot), 0.0);
	EXPECT_DOUBLE_EQ(mgeCore::fromStringToDouble("1.2,3", DecimalSeparator::DotAndComma), 0.0);
	EXPECT_DOUBLE_EQ(mgeCore::fromStringToDouble("12x", DecimalSeparator::Dot), 0.0);
}

TEST(StringToDouble, roundTripWithFormatNumber)
{
	for (const double value : { 0.5, -17.125, 1234.0, 0.0001 })
	{
		EXPECT_DOUBLE_EQ(mgeCore::fromStringToDouble(mgeCore::formatNumber(value, DecimalSeparator::Comma), DecimalSeparator::Comma), value);
		EXPECT_DOUBLE_EQ(mgeCore::fromStringToDouble(mgeCore::formatNumber(value, DecimalSeparator::Dot), DecimalSeparator::Dot), value);
	}
}

// ---------- isControlCharacter ----------

TEST(ControlCharacter, controlCharactersAreDetected)
{
	EXPECT_TRUE(mgeCore::isControlCharacter(""));
	EXPECT_TRUE(mgeCore::isControlCharacter("\b"));
	EXPECT_TRUE(mgeCore::isControlCharacter("\t"));
	EXPECT_TRUE(mgeCore::isControlCharacter("\r"));
	EXPECT_TRUE(mgeCore::isControlCharacter("\x1B")); //Esc
	EXPECT_TRUE(mgeCore::isControlCharacter("\x7F")); //DEL
	EXPECT_TRUE(mgeCore::isControlCharacter(std::string_view("\0", 1)));
}

TEST(ControlCharacter, printableCharactersAreNotControl)
{
	EXPECT_FALSE(mgeCore::isControlCharacter(" "));
	EXPECT_FALSE(mgeCore::isControlCharacter("a"));
	EXPECT_FALSE(mgeCore::isControlCharacter("~"));
	EXPECT_FALSE(mgeCore::isControlCharacter("\xC3\xA9")); //UTF-8 "e acute"
}
