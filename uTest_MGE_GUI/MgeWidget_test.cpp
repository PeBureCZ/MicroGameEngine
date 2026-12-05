#include "gtest/gtest.h"

#include <memory>
#include <stdexcept>

#include "MgeWidget.h"

#include "../uTest_common/MgeTestEnvironment.h"

namespace
{
	/**plain widget (no graphics) that records the onInitialize() calls*/
	class CountingWidget : public MgeWidget
	{
	public:
		CountingWidget()
			: MgeWidget(FPoint(), ISize(10, 10))
		{
		}

		using MgeWidget::getSelfPtr;

		int initializeCount = 0;
		std::shared_ptr<MgeActor> parentSeenOnInitialize;
		bool throwOnInitialize = false;

	protected:
		void onInitialize() override
		{
			++initializeCount;
			parentSeenOnInitialize = getParent();
			if (throwOnInitialize)
				throw std::runtime_error("onInitialize failed");
		}
	};

	std::shared_ptr<CountingWidget> makeCountingWidget()
	{
		return std::make_shared<CountingWidget>();
	}
}

// ---------- initialize() / onInitialize() ----------

TEST(MgeWidget, newWidgetIsNotInitialized)
{
	auto widget = makeCountingWidget();
	EXPECT_FALSE(widget->isInitialized());
	EXPECT_EQ(widget->initializeCount, 0);
}

TEST(MgeWidget, initializeRunsOnInitializeOnce)
{
	auto widget = makeCountingWidget();
	widget->initialize();

	EXPECT_TRUE(widget->isInitialized());
	EXPECT_EQ(widget->initializeCount, 1);
}

TEST(MgeWidget, secondInitializeIsIgnored)
{
	auto widget = makeCountingWidget();
	widget->initialize();

	EXPECT_MGE_ASSERT(widget->initialize());
	EXPECT_TRUE(widget->isInitialized());
	EXPECT_EQ(widget->initializeCount, 1);
}

TEST(MgeWidget, baseWidgetCanBeInitialized)
{
	auto widget = mge::createWidget();
	EXPECT_FALSE(widget->isInitialized());
	widget->initialize();
	EXPECT_TRUE(widget->isInitialized());
}

TEST(MgeWidget, exceptionFromOnInitializeIsCaught)
{
	auto widget = makeCountingWidget();
	widget->throwOnInitialize = true;

	EXPECT_MGE_ASSERT(widget->initialize());
	EXPECT_TRUE(widget->isInitialized()); //not retried
	EXPECT_EQ(widget->initializeCount, 1);
}

// ---------- addWidget() ----------

TEST(MgeWidget, addWidgetLinksParentAndInitializesChild)
{
	auto parent = mge::createWidget();
	auto child = makeCountingWidget();

	parent->addWidget(child);

	EXPECT_EQ(child->getParent(), parent);
	ASSERT_EQ(parent->getChildren().size(), 1u);
	EXPECT_EQ(parent->getChildren().front(), child);
	EXPECT_TRUE(child->isInitialized());
	EXPECT_EQ(child->initializeCount, 1);
}

TEST(MgeWidget, onInitializeAlreadySeesTheParent)
{
	auto parent = mge::createWidget();
	auto child = makeCountingWidget();

	parent->addWidget(child);

	EXPECT_EQ(child->parentSeenOnInitialize, parent);
}

TEST(MgeWidget, addWidgetDoesNotReinitializeInitializedChild)
{
	auto parent = mge::createWidget();
	auto child = makeCountingWidget();
	child->initialize();

	parent->addWidget(child);

	EXPECT_EQ(child->initializeCount, 1);
	EXPECT_EQ(child->getParent(), parent);
}

TEST(MgeWidget, movingWidgetToAnotherParentDoesNotReinitialize)
{
	auto firstParent = mge::createWidget();
	auto secondParent = mge::createWidget();
	auto child = makeCountingWidget();

	firstParent->addWidget(child);
	secondParent->addWidget(child);

	EXPECT_EQ(child->initializeCount, 1);
	EXPECT_EQ(child->getParent(), secondParent);
	EXPECT_TRUE(firstParent->getChildren().empty());
	ASSERT_EQ(secondParent->getChildren().size(), 1u);
	EXPECT_EQ(secondParent->getChildren().front(), child);
}

// ---------- getSelfPtr() ----------

TEST(MgeWidget, getSelfPtrReturnsTheOwningPointer)
{
	auto widget = makeCountingWidget();
	const auto self = widget->getSelfPtr();
	EXPECT_EQ(self.get(), widget.get());
	EXPECT_EQ(widget.use_count(), 2);
}
