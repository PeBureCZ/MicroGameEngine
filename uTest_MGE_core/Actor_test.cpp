#include "gtest/gtest.h"

#include <memory>

#include "MgeActor.h"
#include "MgeComponents.h"
#include "MgeObject.h"

#include "../uTest_common/MgeTestEnvironment.h"

namespace
{
	/**exposes the protected parts of MgeBasicActor for testing*/
	class TestBasicActor : public MgeBasicActor
	{
	public:
		using MgeBasicActor::getComponentCount;
	};

	mge::Actor makeActor(FPoint position)
	{
		return std::make_shared<MgeActor>(position);
	}

	/**creates a child linked both ways (the engine's addChild() alone does not set the parent link)*/
	mge::Actor makeChild(mge::Actor& parent, FPoint relativePosition)
	{
		auto child = makeActor(relativePosition);
		parent->addChild(child);
		return child;
	}
}

// ---------- MgeObject ----------

TEST(MgeObject, idIsUniquePerInstance)
{
	const MgeObject first;
	const MgeObject second;
	EXPECT_NE(first.getId(), second.getId());
	EXPECT_EQ(first.getId(), first.getId());
}

// ---------- components ----------

TEST(MgeBasicComponent, nameAndType)
{
	MgeBasicComponent component(1234, "speed");
	EXPECT_EQ(component.getType(), 1234u);
	EXPECT_EQ(component.getName(), "speed");
	component.setName("renamed");
	EXPECT_EQ(component.getName(), "renamed");

	const MgeBasicComponent defaultComponent;
	EXPECT_EQ(defaultComponent.getType(), MgePredefinedComponents::UNDEFINED);
	EXPECT_TRUE(defaultComponent.getName().empty());
}

TEST(MgeTransform, defaultTypeAndValues)
{
	MgeTransform transform;
	EXPECT_EQ(transform.getType(), MgePredefinedComponents::TRANSFORM);

	transform.setPosition(FPoint(1.f, 2.f));
	transform.setSize(FSize(3.f, 4.f));
	transform.setRotation(5.f);
	EXPECT_EQ(transform.getPosition(), FPoint(1.f, 2.f));
	EXPECT_EQ(transform.getSize(), FSize(3.f, 4.f));
	EXPECT_EQ(transform.getRotation(), 5.f);
}

// ---------- MgeBasicActor component lookup ----------

TEST(MgeBasicActor, findsComponentByTypeInSmallList)
{
	TestBasicActor actor;
	auto speed = std::make_shared<MgeBasicComponent>(60001, "speed");
	auto health = std::make_shared<MgeBasicComponent>(60002, "health");
	actor.addComponent(speed);
	actor.addComponent(health);

	EXPECT_EQ(actor.getComponentCount(), 2u);
	EXPECT_EQ(actor.editComponent(60002), health);
	EXPECT_EQ(actor.editComponent(60001), speed);
	EXPECT_EQ(actor.editComponent(60003), nullptr);
}

TEST(MgeBasicActor, keepsComponentsSortedInLargeList)
{
	//16+ components switch the lookup to binary search over a sorted list
	TestBasicActor actor;
	for (uint64_t type = 60040; type > 60000; type -= 2) //added in descending order
		actor.addComponent(std::make_shared<MgeBasicComponent>(type));

	ASSERT_EQ(actor.getComponentCount(), 20u);
	const auto& components = actor.getComponents();
	for (size_t i = 1; i < components.size(); ++i)
		EXPECT_LT(components[i - 1]->getType(), components[i]->getType());

	for (uint64_t type = 60002; type <= 60040; type += 2)
	{
		auto found = actor.editComponent(type);
		ASSERT_NE(found, nullptr);
		EXPECT_EQ(found->getType(), type);
	}
}

// with 16+ components editComponent() uses binary search: a missing type (between or above stored types)
// asserts (wrong usage) and returns nullptr, never the neighbouring component
TEST(MgeBasicActor, largeListReturnsNullForMissingType)
{
	TestBasicActor actor;
	for (uint64_t type = 60002; type <= 60040; type += 2) //only even types
		actor.addComponent(std::make_shared<MgeBasicComponent>(type));

	ASSERT_EQ(actor.getComponentCount(), 20u);
	EXPECT_MGE_ASSERT(EXPECT_EQ(actor.editComponent(60011), nullptr)); //between stored types
	EXPECT_MGE_ASSERT(EXPECT_EQ(actor.editComponent(60099), nullptr)); //above all stored types
}

// ---------- MgeActor transform ----------

TEST(MgeActor, hasDefaultComponent)
{
	auto actor = makeActor(FPoint());
	EXPECT_EQ(actor->getComponents().size(), 1u);
	EXPECT_EQ(actor->getMgeDefaultComponent().getType(), MgePredefinedComponents::MGE_DEFAULT);
	EXPECT_NE(actor->editComponent(MgePredefinedComponents::MGE_DEFAULT), nullptr);
}

TEST(MgeActor, positionWithoutParent)
{
	auto actor = makeActor(FPoint(10.f, 20.f));
	EXPECT_EQ(actor->getRelativePosition(), FPoint(10.f, 20.f));
	EXPECT_EQ(actor->getAbsolutePosition(), FPoint(10.f, 20.f));

	actor->setAbsolutePosition(FPoint(5.f, 6.f));
	EXPECT_EQ(actor->getRelativePosition(), FPoint(5.f, 6.f));
	EXPECT_EQ(actor->getAbsolutePosition(), FPoint(5.f, 6.f));
}

TEST(MgeActor, childPositionIsRelativeToParent)
{
	auto parent = makeActor(FPoint(100.f, 100.f));
	auto child = makeChild(parent, FPoint(10.f, 20.f));

	EXPECT_EQ(child->getParent(), parent);
	EXPECT_EQ(child->getRelativePosition(), FPoint(10.f, 20.f));
	EXPECT_EQ(child->getAbsolutePosition(), FPoint(110.f, 120.f));

	parent->setAbsolutePosition(FPoint(0.f, 0.f));
	EXPECT_EQ(child->getAbsolutePosition(), FPoint(10.f, 20.f)); //child follows the parent

	child->setAbsolutePosition(FPoint(50.f, 50.f));
	EXPECT_EQ(child->getRelativePosition(), FPoint(50.f, 50.f));

	parent->setAbsolutePosition(FPoint(1.f, 1.f));
	EXPECT_EQ(child->getAbsolutePosition(), FPoint(51.f, 51.f));
	EXPECT_EQ(child->getRelativePosition(), FPoint(50.f, 50.f));
}

TEST(MgeActor, positionOffsetIsHiddenFromRelativePosition)
{
	auto actor = makeActor(FPoint(10.f, 10.f));
	actor->setPositionOffset(FPoint(5.f, -5.f));

	EXPECT_EQ(actor->getPositionOffset(), FPoint(5.f, -5.f));
	EXPECT_EQ(actor->getRelativePosition(), FPoint(10.f, 10.f));
	EXPECT_EQ(actor->getAbsolutePosition(), FPoint(15.f, 5.f));

	actor->setRelativePosition(FPoint(0.f, 0.f));
	EXPECT_EQ(actor->getRelativePosition(), FPoint(0.f, 0.f));
	EXPECT_EQ(actor->getAbsolutePosition(), FPoint(5.f, -5.f));
}

TEST(MgeActor, rotationIsAccumulatedThroughParents)
{
	auto parent = makeActor(FPoint());
	auto child = makeChild(parent, FPoint());

	parent->setRelativeRotation(30.f);
	child->setRelativeRotation(15.f);
	EXPECT_FLOAT_EQ(child->getRelativeRotation(), 15.f);
	EXPECT_FLOAT_EQ(child->getAbsoluteRotation(), 45.f);

	child->setAbsoluteRotation(90.f);
	EXPECT_FLOAT_EQ(child->getRelativeRotation(), 60.f);
	EXPECT_FLOAT_EQ(child->getAbsoluteRotation(), 90.f);
}

// ---------- MgeActor hierarchy ----------

TEST(MgeActor, masterParentIsRootOfHierarchy)
{
	auto root = makeActor(FPoint());
	auto middle = makeChild(root, FPoint());
	auto leaf = makeChild(middle, FPoint());

	EXPECT_EQ(leaf->getMasterParent(), root);
	EXPECT_EQ(middle->getMasterParent(), root);
	EXPECT_EQ(root->getMasterParent(), nullptr);
}

TEST(MgeActor, addChildAtIndex)
{
	auto parent = makeActor(FPoint());
	auto first = makeChild(parent, FPoint());
	auto last = makeChild(parent, FPoint());
	auto inserted = makeActor(FPoint());
	parent->addChild(inserted, 1);

	const auto& children = parent->getChildren();
	ASSERT_EQ(children.size(), 3u);
	EXPECT_EQ(children[0], first);
	EXPECT_EQ(children[1], inserted);
	EXPECT_EQ(children[2], last);
}

TEST(MgeActor, removeChildDetachesIt)
{
	auto parent = makeActor(FPoint(10.f, 10.f));
	auto byPointer = makeChild(parent, FPoint(1.f, 1.f));
	auto byId = makeChild(parent, FPoint(2.f, 2.f));

	EXPECT_TRUE(parent->removeChild(byPointer));
	EXPECT_EQ(byPointer->getParent(), nullptr);
	EXPECT_EQ(byPointer->getAbsolutePosition(), FPoint(1.f, 1.f));

	EXPECT_TRUE(parent->removeChild(byId->getId()));
	EXPECT_EQ(byId->getParent(), nullptr);
	EXPECT_TRUE(parent->getChildren().empty());
}

TEST(MgeActor, addChildSetsParentOfChild)
{
	auto parent = makeActor(FPoint());
	auto child = makeActor(FPoint());
	parent->addChild(child);
	EXPECT_EQ(child->getParent(), parent);
}

TEST(MgeActor, destroyActorRemovesWholeSubtree)
{
	auto root = makeActor(FPoint());
	auto branch = makeChild(root, FPoint());
	auto leaf = makeChild(branch, FPoint());
	std::weak_ptr<MgeActor> branchObserver = branch;
	std::weak_ptr<MgeActor> leafObserver = leaf;
	branch.reset();
	leaf.reset();

	EXPECT_TRUE(mge::destroyActor(root->getChildren().front()));
	EXPECT_TRUE(root->getChildren().empty());
	EXPECT_TRUE(branchObserver.expired());
	EXPECT_TRUE(leafObserver.expired());
}

TEST(MgeActor, destroyActorWithoutParentReturnsFalse)
{
	auto lonely = makeActor(FPoint());
	EXPECT_FALSE(mge::destroyActor(lonely));
}

// ---------- MgeActor self pointer (enable_shared_from_this) ----------

namespace
{
	/**exposes the protected getSelf() for testing*/
	class SelfAwareActor : public MgeActor
	{
	public:
		using MgeActor::MgeActor;
		using MgeActor::getSelf;
	};
}

TEST(MgeActor, defaultConstructorStartsDetachedAtOrigin)
{
	auto actor = std::make_shared<MgeActor>();
	EXPECT_EQ(actor->getRelativePosition(), FPoint());
	EXPECT_EQ(actor->getParent(), nullptr);
	EXPECT_TRUE(actor->getChildren().empty());
}

TEST(MgeActor, getSelfReturnsTheOwningPointer)
{
	auto actor = std::make_shared<SelfAwareActor>(FPoint(1.f, 2.f));
	const auto self = actor->getSelf();
	EXPECT_EQ(self.get(), actor.get());
	EXPECT_EQ(actor.use_count(), 2); //shares ownership, no second control block
}

TEST(MgeActor, getSelfWithoutSharedOwnerReturnsNull)
{
	SelfAwareActor stackActor{ FPoint() };
	std::shared_ptr<MgeActor> self = std::make_shared<MgeActor>();
	EXPECT_MGE_ASSERT(self = stackActor.getSelf());
	EXPECT_EQ(self, nullptr);
}

// ---------- MgeActor addChild (parent link, reparenting) ----------

TEST(MgeActor, addChildLinksParentBothWays)
{
	auto parent = makeActor(FPoint());
	auto child = makeActor(FPoint());
	parent->addChild(child);

	EXPECT_EQ(child->getParent(), parent);
	ASSERT_EQ(parent->getChildren().size(), 1u);
	EXPECT_EQ(parent->getChildren().front(), child);
}

TEST(MgeActor, childDoesNotKeepParentAlive)
{
	auto parent = makeActor(FPoint());
	auto child = makeChild(parent, FPoint());
	std::weak_ptr<MgeActor> parentObserver = parent;

	parent.reset();
	EXPECT_TRUE(parentObserver.expired()); //parent link is weak, no ownership cycle
	EXPECT_EQ(child->getParent(), nullptr);
}

TEST(MgeActor, addChildNullIsRejected)
{
	auto parent = makeActor(FPoint());
	mge::Actor child;
	EXPECT_MGE_ASSERT(parent->addChild(child));
	EXPECT_TRUE(parent->getChildren().empty());
}

TEST(MgeActor, addChildMovesChildFromPreviousParent)
{
	auto oldParent = makeActor(FPoint(100.f, 100.f));
	auto newParent = makeActor(FPoint(10.f, 10.f));
	auto child = makeChild(oldParent, FPoint(1.f, 2.f));

	newParent->addChild(child);

	EXPECT_TRUE(oldParent->getChildren().empty());
	ASSERT_EQ(newParent->getChildren().size(), 1u);
	EXPECT_EQ(newParent->getChildren().front(), child);
	EXPECT_EQ(child->getParent(), newParent);
	EXPECT_EQ(child->getRelativePosition(), FPoint(1.f, 2.f));
	EXPECT_EQ(child->getAbsolutePosition(), FPoint(11.f, 12.f)); //follows the new parent
}

TEST(MgeActor, addChildMovesChildToIndexInNewParent)
{
	auto oldParent = makeActor(FPoint());
	auto newParent = makeActor(FPoint());
	auto first = makeChild(newParent, FPoint());
	auto last = makeChild(newParent, FPoint());
	auto moved = makeChild(oldParent, FPoint());

	newParent->addChild(moved, 1);

	EXPECT_TRUE(oldParent->getChildren().empty());
	const auto& children = newParent->getChildren();
	ASSERT_EQ(children.size(), 3u);
	EXPECT_EQ(children[0], first);
	EXPECT_EQ(children[1], moved);
	EXPECT_EQ(children[2], last);
}

TEST(MgeActor, addChildToSameParentMovesItToEnd)
{
	auto parent = makeActor(FPoint());
	auto a = makeChild(parent, FPoint());
	auto b = makeChild(parent, FPoint());
	auto c = makeChild(parent, FPoint());

	parent->addChild(a);

	const auto& children = parent->getChildren();
	ASSERT_EQ(children.size(), 3u); //not duplicated
	EXPECT_EQ(children[0], b);
	EXPECT_EQ(children[1], c);
	EXPECT_EQ(children[2], a);
	EXPECT_EQ(a->getParent(), parent);
}

TEST(MgeActor, movedSubtreeKeepsItsOwnChildren)
{
	auto oldParent = makeActor(FPoint());
	auto newParent = makeActor(FPoint(5.f, 5.f));
	auto branch = makeChild(oldParent, FPoint(1.f, 1.f));
	auto leaf = makeChild(branch, FPoint(1.f, 1.f));

	newParent->addChild(branch);

	EXPECT_EQ(leaf->getParent(), branch);
	EXPECT_EQ(leaf->getMasterParent(), newParent);
	EXPECT_EQ(leaf->getAbsolutePosition(), FPoint(7.f, 7.f));
}

TEST(MgeActor, destroyActorRemovesReparentedChildFromNewParentOnly)
{
	auto oldParent = makeActor(FPoint());
	auto newParent = makeActor(FPoint());
	auto child = makeChild(oldParent, FPoint());
	newParent->addChild(child);
	std::weak_ptr<MgeActor> childObserver = child;
	child.reset();

	EXPECT_TRUE(mge::destroyActor(newParent->getChildren().front()));
	EXPECT_TRUE(newParent->getChildren().empty());
	EXPECT_TRUE(oldParent->getChildren().empty());
	EXPECT_TRUE(childObserver.expired());
}

TEST(MgeActor, addChildToParentWithoutSharedOwnerDoesNotAttach)
{
	SelfAwareActor stackParent{ FPoint() };
	auto child = makeActor(FPoint());

	EXPECT_MGE_ASSERT(stackParent.addChild(child));
	EXPECT_TRUE(stackParent.getChildren().empty());
	EXPECT_EQ(child->getParent(), nullptr);
}

TEST(MgeActor, addChildToNewParentRemoveItFromOldParent)
{
	auto oldParent = makeActor(FPoint());
	auto child = makeChild(oldParent, FPoint());
	auto newParent = makeActor(FPoint());
	newParent->addChild(child);

	EXPECT_EQ(child->getParent(), newParent);
	EXPECT_EQ(oldParent->getChildren().size(), 0);
}

TEST(MgeActor, addChildToSameParentAtLastIndex)
{
	auto parent = makeActor(FPoint());
	auto a = makeChild(parent, FPoint());
	auto b = makeChild(parent, FPoint());

	EXPECT_MGE_ASSERT(parent->addChild(a, 9));
	const auto& children = parent->getChildren();
	ASSERT_EQ(children.size(), 2);
	EXPECT_EQ(children[0], b);
	EXPECT_EQ(children[1], a);
}

TEST(MgeActor, addChildWithWrongIndex)
{
	auto parent = makeActor(FPoint());
	auto a = makeChild(parent, FPoint());
	auto b = makeChild(parent, FPoint());
	auto c = makeActor(FPoint());
	//add to wrong index - expected assert
	EXPECT_MGE_ASSERT(parent->addChild(c, 9));
	const auto& children = parent->getChildren();
	ASSERT_EQ(children.size(), 3);
	EXPECT_EQ(children[0], a);
	EXPECT_EQ(children[1], b);
	EXPECT_EQ(children[2], c);
}

TEST(MgeActor, addChildFromOldParentsChildrenVector)
{
	auto oldParent = makeActor(FPoint());
	auto newParent = makeActor(FPoint());
	makeChild(oldParent, FPoint()); //owned only by oldParent
	EXPECT_EQ(oldParent->getChildren().size(), 1);

	auto& firstActor = oldParent->editChildren().front(); //taken from oldParent's children vector!
	newParent->addChild(firstActor);

	EXPECT_TRUE(oldParent->getChildren().empty());
	ASSERT_EQ(newParent->getChildren().size(), 1);
	EXPECT_EQ(newParent->getChildren().front()->getParent(), newParent);
}

TEST(MgeActor, childParentRecursion)
{
	{
		auto a = makeActor(FPoint());
		auto b = makeActor(FPoint());
		auto c = makeActor(FPoint());
		a->addChild(b);
		b->addChild(c);
		EXPECT_MGE_ASSERT(c->addChild(a)); //should assert and not create a recursion
	}

	{
		auto a = makeActor(FPoint());
		auto b = makeActor(FPoint());
		auto c = makeActor(FPoint());
		auto d = makeActor(FPoint());
		auto e = makeActor(FPoint());
		auto f = makeActor(FPoint());
		auto g = makeActor(FPoint());
		auto h = makeActor(FPoint());
		a->addChild(b);
		b->addChild(c);
		c->addChild(d);
		d->addChild(e);
		e->addChild(f);
		f->addChild(g);
		g->addChild(h);
		EXPECT_MGE_ASSERT(h->addChild(a)); //should assert and not create a recursion
		EXPECT_EQ(a->getParent(), nullptr); //a is still the root and has no parent
		EXPECT_EQ(h->getChildren().size(), 0);
	}
}

TEST(MgeActor, failWithLotOfParents)
{
	auto makeAlotOfActors = []()
		{
			constexpr int MAX_ACTORS = 500;
			MgeActor::setActorMaxChild_global(MAX_ACTORS);
			mge::Actor lastActor = makeActor(FPoint());
			std::vector<mge::Actor> actors;
			for (int i = 0; i < MAX_ACTORS * 2 + 1; ++i)
			{
				auto newActor = makeActor(FPoint());
				lastActor->addChild(newActor);
				lastActor = newActor;
				actors.emplace_back(newActor);
			}
		};

	EXPECT_MGE_ASSERT(makeAlotOfActors());
}
