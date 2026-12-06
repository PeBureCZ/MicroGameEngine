#include "gtest/gtest.h"

#include "MgeButton.h"

#include "../uTest_common/MgeTestEnvironment.h"


namespace
{
	class MgeButton_mock : public MgeButton
	{
	public:
		MgeButton_mock(const FPoint& newPosition, mgeType::Size<int> newSize, GraphicItemLayer layer = GraphicItemLayer::GUI_LAYER)
			: MgeButton(newPosition, newSize, layer)
		{

		}
		using MgeButton::getSelfPtr;
	};


}

TEST(MgeButton_mock, basicButtonTextTest)
{
	auto button = std::make_shared<MgeButton_mock>(FPoint(), ISize(10, 10));

	button->setButtonText(L"Test");
	EXPECT_EQ(button->getButtonText(), "Test");

	button->setButtonText(L"ěščřžýáíé你好世界");
	EXPECT_EQ(mgeCore::fromUTF8(button->getButtonText()), L"ěščřžýáíé你好世界");

	button->editButtonText(L"你好世界");
	EXPECT_EQ(mgeCore::fromUTF8(button->getButtonText()), L"你好世界");

	button->editButtonText(L"ěščřžýáíé你好世界", -1, GuiAlign::BottomCenter);
	EXPECT_EQ(mgeCore::fromUTF8(button->getButtonText()), L"ěščřžýáíé你好世界");
	EXPECT_EQ(button->getButtonTextObject().getAlign(), GuiAlign::BottomCenter);
}

TEST(MgeButton_mock, buttonTextAlignment)
{
	auto button = std::make_shared<MgeButton_mock>(FPoint(), ISize(10, 10));

	//no text yet, alignment is undefined
	EXPECT_MGE_ASSERT(button->editButtonText(L"ěščřžýáíé你好世界", -1, GuiAlign::Undefined));

	button->setButtonText(L"ěščřžýáíé你好世界", 12, GuiAlign::BottomCenter);
	EXPECT_EQ(button->getButtonTextObject().getAlign(), GuiAlign::BottomCenter);

	button->editButtonText(L"1");
	EXPECT_EQ(button->getButtonTextObject().getAlign(), GuiAlign::BottomCenter);
	button->editButtonText(L"1", -1, GuiAlign::Undefined);
	EXPECT_EQ(button->getButtonTextObject().getAlign(), GuiAlign::BottomCenter);
	button->editButtonText(L"ščřčř", -1, GuiAlign::TopLeft);
	EXPECT_EQ(button->getButtonTextObject().getAlign(), GuiAlign::TopLeft);
	button->editButtonText(L"123", 16, GuiAlign::Undefined);
	EXPECT_EQ(button->getButtonTextObject().getAlign(), GuiAlign::TopLeft);
}
