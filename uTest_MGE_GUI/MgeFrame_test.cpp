#include "gtest/gtest.h"

#include <optional>

#include "MgeFrame.h"
#include "../uTest_common/MgeTestEnvironment.h"

namespace
{
	class MgeFrame_mock : public MgeFrame
	{
	public:
		MgeFrame_mock(const FPoint& newPosition, const ISize& newSize, GraphicItemLayer layer = GraphicItemLayer::GUI_LAYER)
			: MgeFrame(newPosition, newSize, layer)
		{}

		MgeFrame_mock(const FPoint& newPosition, const TextureId& textureId, GraphicItemLayer layer = GraphicItemLayer::GUI_LAYER)
			: MgeFrame(newPosition, textureId, layer)
		{}

		ISize getLastLayoutSize_mock() const noexcept
		{
			return MgeFrame::getLastLayoutSize();
		}
	};
}

TEST(MgeFrame_mock, imageFrameSizeTest)
{
	auto exePath = Mge::getExecutableLocation();
	std::filesystem::path imagePath;
	try
	{
		imagePath = exePath.parent_path().parent_path() / "design" / "mge_logo_2e_tile_top_joints.png";
	}
	catch (const std::exception&)
	{
		EXPECT_TRUE(false);
	}

	const bool validPath = std::filesystem::exists(imagePath);
	EXPECT_TRUE(validPath);

	if (validPath)
	{
		TextureId txt = TextureId(imagePath);
		EXPECT_NE(txt, TextureId());
		auto frame = std::make_shared<MgeFrame_mock>(FPoint(), txt);

		MgeImage img = MgeImage::loadTexture(imagePath.string());
		ISize origImgSize = img.getSize();
		EXPECT_NE(origImgSize, ISize(0, 0));
		EXPECT_NE(origImgSize, ISize(-1, -1));
		EXPECT_NE(origImgSize, ISize(1, 1));

		EXPECT_NE(origImgSize, frame->getLastLayoutSize_mock());
		frame->layout();
		EXPECT_EQ(frame->getSize(), origImgSize);

		auto doubledSize = ISize(frame->getSize().width * 2, frame->getSize().height * 2);
		frame->setSize(doubledSize);

		ISize newSize;
		auto& graphicComponent = frame->getGraphicComponent();
		if (std::holds_alternative<MgeImage>(graphicComponent))
		{
			const auto& img = std::get<MgeImage>(graphicComponent);
			newSize = img.getSize();
		}

		//no layout yet, so the graphic scale should be updated to match the new size
		EXPECT_EQ(newSize, origImgSize); 

		frame->layout();
		if (std::holds_alternative<MgeImage>(graphicComponent))
		{
			const auto& img = std::get<MgeImage>(graphicComponent);
			newSize = img.getSize();
		}
		EXPECT_EQ(newSize, doubledSize);
	}

}