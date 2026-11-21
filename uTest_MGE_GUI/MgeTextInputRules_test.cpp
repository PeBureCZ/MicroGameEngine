#include "gtest/gtest.h"

#include <string>

#include "MgeTextInputRules.h"

namespace
{
	/**simulates typing: every character is checked with the line it would produce*/
	std::wstring typeText(const TextInputRule& rule, std::wstring_view typed, std::wstring line = L"")
	{
		for (const wchar_t character : typed)
		{
			const std::wstring candidate = line + character;
			if (rule(character, candidate))
				line = candidate;
		}
		return line;
	}

	bool accepts(const TextInputRule& rule, std::wstring_view candidate)
	{
		return rule(candidate.back(), candidate);
	}
}

using namespace mge::inputRules;

// ---------- character lists ----------

TEST(InputRuleAllowChars, onlyListedCharactersPass)
{
	const auto rule = allowChars(L"+-*");
	EXPECT_EQ(typeText(rule, L"1+2-3*4/5"), L"+-*");
}

TEST(InputRuleAllowChars, utf8Overload)
{
	const auto rule = allowChars(std::string_view("\xC3\xA1" "b")); //"a acute" and 'b'
	EXPECT_EQ(typeText(rule, L"aábc"), L"áb");
}

TEST(InputRuleDenyChars, listedCharactersAreRejected)
{
	const auto rule = denyChars(L" \t");
	EXPECT_EQ(typeText(rule, L"no spaces\there"), L"nospaceshere");
}

TEST(InputRuleDenyChars, utf8Overload)
{
	const auto rule = denyChars(std::string_view("\xE2\x82\xAC")); //euro sign
	EXPECT_EQ(typeText(rule, L"5€"), L"5");
}

TEST(InputRuleDenyChars, emptyListAcceptsEverything)
{
	EXPECT_EQ(typeText(denyChars(L""), L"anything!"), L"anything!");
	EXPECT_EQ(typeText(allowChars(L""), L"anything!"), L"");
}

TEST(InputRuleCharRange, inclusiveRange)
{
	const auto rule = charRange(L'a', L'f');
	EXPECT_EQ(typeText(rule, L"abcdefgh`"), L"abcdef");
}

// ---------- maxLength ----------

TEST(InputRuleMaxLength, stopsAtLimit)
{
	EXPECT_EQ(typeText(maxLength(3), L"abcdef"), L"abc");
	EXPECT_EQ(typeText(maxLength(0), L"abc"), L"");
}

TEST(InputRuleMaxLength, countsExistingText)
{
	EXPECT_EQ(typeText(maxLength(4), L"xyz", L"ab"), L"abxy");
}

// ---------- number ----------

TEST(InputRuleNumber, defaultAcceptsSignedDecimals)
{
	const auto rule = number();
	EXPECT_EQ(typeText(rule, L"-12.50"), L"-12.50");
	EXPECT_EQ(typeText(rule, L"7,25"), L"7,25");
	EXPECT_EQ(typeText(rule, L"00012"), L"00012"); //leading zeros allowed
}

TEST(InputRuleNumber, rejectsNonNumericCharacters)
{
	const auto rule = number();
	EXPECT_EQ(typeText(rule, L"1a2b3"), L"123");
	EXPECT_EQ(typeText(rule, L"1-2"), L"12");     //minus only at the start
	EXPECT_EQ(typeText(rule, L"1.2.3"), L"1.23"); //only one separator
	EXPECT_EQ(typeText(rule, L"1.2,3"), L"1.23");
}

TEST(InputRuleNumber, separatorNeedsDigitBefore)
{
	const auto rule = number();
	EXPECT_FALSE(accepts(rule, L"."));
	EXPECT_FALSE(accepts(rule, L"-."));
	EXPECT_TRUE(accepts(rule, L"-"));
	EXPECT_TRUE(accepts(rule, L"0."));
}

TEST(InputRuleNumber, separatorSetting)
{
	NumberRuleSettings dotOnly;
	dotOnly.m_separator = mgeCore::DecimalSeparator::Dot;
	EXPECT_EQ(typeText(number(dotOnly), L"1,5.5"), L"15.5");

	NumberRuleSettings commaOnly;
	commaOnly.m_separator = mgeCore::DecimalSeparator::Comma;
	EXPECT_EQ(typeText(number(commaOnly), L"1.5,5"), L"15,5");
}

TEST(InputRuleNumber, maxDecimals)
{
	NumberRuleSettings settings;
	settings.m_maxDecimals = 2;
	EXPECT_EQ(typeText(number(settings), L"3.14159"), L"3.14");

	settings.m_maxDecimals = 0; //integers only
	EXPECT_EQ(typeText(number(settings), L"3.14"), L"314");
}

TEST(InputRuleNumber, maxIntegerDigits)
{
	NumberRuleSettings settings;
	settings.m_maxIntegerDigits = 3;
	EXPECT_EQ(typeText(number(settings), L"-12345.67"), L"-123.67");
}

TEST(InputRuleNumber, negativeCanBeDisabled)
{
	NumberRuleSettings settings;
	settings.m_allowNegative = false;
	EXPECT_EQ(typeText(number(settings), L"-42"), L"42");
}

TEST(InputRuleNumber, invalidExistingTextBlocksTyping)
{
	EXPECT_EQ(typeText(number(), L"123", L"abc"), L"abc");
}

// ---------- anyOf ----------

TEST(InputRuleAnyOf, acceptsWhenAnyRuleAccepts)
{
	const auto rule = anyOf({ charRange(L'a', L'z'), allowChars(L"_") });
	EXPECT_EQ(typeText(rule, L"my_Var 1"), L"my_ar");
}

TEST(InputRuleAnyOf, emptyListRejectsEverything)
{
	EXPECT_EQ(typeText(anyOf({}), L"abc"), L"");
}

TEST(InputRuleCustom, lambdaWithRuleSignature)
{
	const TextInputRule upperOnly = [](wchar_t newChar, std::wstring_view) { return newChar >= L'A' && newChar <= L'Z'; };
	EXPECT_EQ(typeText(anyOf({ upperOnly, charRange(L'0', L'9') }), L"aB3c"), L"B3");
}
