#include "MainScreen.h"

#include <filesystem>
#include <algorithm>

#include "MgeButton.h"
#include "MlEvent.h"
#include "MgeSizer.h"
#include "version.h"
#include "MgeWindow.h"
#include "MgeTextFrame.h"
#include "MgeImage.h"
#include "GlobalFunctions.h"
#include "MgeRollMenu.h"

namespace
{
	constexpr int MAX_WIDGET_SIZE_PXLS = 7680;
	constexpr int BUTTON_SPACING_PXLS = 14;
	constexpr unsigned int BUTTON_FONT_SIZE_PXLS = 16;
	constexpr MgeColor WHITE_TEXT_COLOR = MgeColor(255, 255, 255);
	constexpr MgeColor DISABLED_LABEL_COLOR = MgeColor(255, 255, 255, 140); //semi-transparent white
}

void MainScreen::onInitialize()
{
	//catch resize-event when the render window is resized
	bindEvent<ResizeWindowEvent>([this](const ResizeWindowEvent& resizeEvent) { onResize(resizeEvent.m_newWindowSize); });

	m_mainFrame = Mge::createFrame(FPoint(), ISize(410, 610));
	m_mainFrame->setAlignment(GuiAlign::MiddleCenter);
	m_mainFrame->setColor(MgeColor (190, 190, 205));
	addWidget(m_mainFrame);

	m_mainSizer = Mge::createSizer(SizerType::HORIZONTAL);
	m_mainFrame->addWidget(m_mainSizer);

	auto helloTextFrame = Mge::createTextFrame(FPoint(0.f, -35), ISize(1, 1), "", 30, GUI_LAYER, MgeColor(), MgeColor(120, 120, 120));
	helloTextFrame->addTextLine("Hello MGE app!", 25, MgeColor(47, 55, 145));
	helloTextFrame->setAlignment(GuiAlign::TopCenter);
	helloTextFrame->setTextsAlign(GuiAlign::TopCenter);
	helloTextFrame->setColor(0, 0, 255, 100); //transparent
	m_mainFrame->addWidget(helloTextFrame);

	std::string frameText_Str = "MGE version: " + Mge::getVersion();
	auto versionFrame = Mge::createTextFrame(FPoint(10, -5), ISize(1, 1), "");
	versionFrame->addTextLine(frameText_Str, 12, WHITE_TEXT_COLOR);
	versionFrame->setTextsAlign(GuiAlign::BottomLeft);
	versionFrame->setAlignment(GuiAlign::BottomLeft);
	m_mainFrame->addWidget(versionFrame);

	makeSimpleGui();
	makeArcButtons();
	makePngButtons();
}

void MainScreen::clickOnExitButton()
{
	sendEvent(AppTermination{});
}

void MainScreen::onResize(const ISize& newSize)
{
	_ASSERT(m_mainFrame && newSize != ISize());
	constexpr int borderSize_pxls = 40;
	if (m_mainFrame && newSize.width > borderSize_pxls * 2 && newSize.height > borderSize_pxls * 2)
	{
		if (const auto& parent = std::dynamic_pointer_cast<MgeWidget>(m_mainFrame->editParent()))
		{
			m_mainFrame->setSize(ISize(newSize.width - borderSize_pxls * 2, newSize.height - borderSize_pxls * 2));
			parent->layout();
		}
	}
}

void MainScreen::makeSimpleGui()
{
	_ASSERT(m_mainSizer);
	if (!m_mainSizer)
		return;

	auto simpleButtonsMainSizer = Mge::createSizer(SizerType::VERTICAL);
	m_mainSizer->addWidget(simpleButtonsMainSizer);

	auto simpleButtonsFrame = Mge::createFrame();
	simpleButtonsMainSizer->addWidget(simpleButtonsFrame);
	auto simpleButtonsSizer = Mge::createSizer(SizerType::VERTICAL);
	simpleButtonsFrame->addWidget(simpleButtonsSizer);
	simpleButtonsFrame->setBorder(BorderSide::Right, 3);

	createTitleText(simpleButtonsSizer, L"Simple buttons");
	ISize BUTTON_SIZE = ISize(240, 52);
	auto makeSpacing = [&](int maxHeight_pxls)
		{
			auto spacing = Mge::createFrame();
			spacing->setMaxSize(ISize(MAX_WIDGET_SIZE_PXLS, maxHeight_pxls));
			spacing->setColor(Mge::Color::INVISIBLE); //transparent
			simpleButtonsSizer->addWidget(spacing);
		};

	auto makeSimpleButton = [&](const std::string& text, const MgeColor& buttonColor, const MgeColor& textColor, VoidCallback onClick)
		{
			auto button = Mge::createButton(FPoint(), BUTTON_SIZE);
			button->setButtonTextColors(WHITE_TEXT_COLOR, MgeColor(235, 164, 52), DISABLED_LABEL_COLOR, WHITE_TEXT_COLOR, WHITE_TEXT_COLOR);
			button->setButtonText(text, BUTTON_FONT_SIZE_PXLS, GuiAlign::MiddleCenter); //text z position is above the default (image) z position
			button->setOnLMBClick(onClick);
			button->setColor(buttonColor);
			auto clickedColor = MgeColor((std::min)(255, buttonColor.r + 50), (std::min)(255, buttonColor.g + 50), (std::min)(255, buttonColor.b + 50));
			auto hoveredColor = MgeColor((std::min)(255, buttonColor.r + 30), (std::min)(255, buttonColor.g + 30), (std::min)(255, buttonColor.b + 30));
			button->setButtonColors(buttonColor, hoveredColor, MgeColor(), clickedColor, clickedColor);
			button->setAlignment(GuiAlign::MiddleCenter);
			const ISize buttonSize = button->getSize();

			auto holder = Mge::createFrame(FPoint(), ISize(1, 1));
			holder->setColor(Mge::Color::INVISIBLE);
			holder->addWidget(button);
			holder->setMinSize(ISize(buttonSize.width, buttonSize.height));
			holder->setMaxSize(ISize(MAX_WIDGET_SIZE_PXLS, buttonSize.height));
			simpleButtonsSizer->addWidget(holder);

			return button;
		};

	//Buttons, vertically centred by the flexible spacings above and below them
	makeSpacing(BUTTON_SPACING_PXLS);
	makeSimpleButton("No border", MgeColor(75, 75, 150), MgeColor(),[]() { /* About button click handler */ });
	makeSpacing(BUTTON_SPACING_PXLS);
	auto borderButton1 = makeSimpleButton("With Border 1", MgeColor(50, 50, 50), MgeColor(), []() { /* About button click handler */ });
	borderButton1->setBorder(BorderSide::All, 3, MgeColor(120, 120, 160));

	makeSpacing(BUTTON_SPACING_PXLS);
	auto borderButton2 = makeSimpleButton("With Border 2", MgeColor(50, 50, 50), MgeColor(), []() { /* About button click handler */ });
	borderButton2->setBorder(BorderSide::All, 4, MgeColor(120, 220, 160));
	makeSpacing(BUTTON_SPACING_PXLS);
	auto borderButton3 = makeSimpleButton("With Border 3", MgeColor(200, 60, 60), MgeColor(), []() { /* About button click handler */ });
	borderButton3->setBorder(BorderSide::All, 1, MgeColor());
	makeSpacing(BUTTON_SPACING_PXLS);

	Mge::RollMenu rollMenu = Mge::createRollMenu(FPoint(), BUTTON_SIZE);
	auto mainButton = rollMenu->getMainButton();
	if (mainButton)
		mainButton->setColor(MgeColor(60, 60, 195));
	rollMenu->setMainButtonText("Basic RollMenu");
	rollMenu->setMinSize(BUTTON_SIZE);
	rollMenu->setMaxSize(BUTTON_SIZE);
	rollMenu->setAlignment(GuiAlign::MiddleCenter);
	rollMenu->addRollButton(L"Menu 1");
	rollMenu->addRollButton(L"Menu 2");
	rollMenu->addRollButton(L"Menu 3");
	auto rollMenuHolder = Mge::createFrame(FPoint(), ISize(1, 1));
	rollMenuHolder->addWidget(rollMenu);
	rollMenuHolder->setColor(Mge::Color::INVISIBLE);
	rollMenuHolder->addWidget(rollMenu);
	rollMenuHolder->setMaxSize(ISize(MAX_WIDGET_SIZE_PXLS, BUTTON_SIZE.height * 2));
	simpleButtonsSizer->addWidget(rollMenuHolder);

	makeSpacing(MAX_WIDGET_SIZE_PXLS);
}

void MainScreen::makeArcButtons()
{
	auto arcButtonsMainSizer = Mge::createSizer(SizerType::VERTICAL);
	m_mainSizer->addWidget(arcButtonsMainSizer);
	auto arcButtonsFrame = Mge::createFrame();
	arcButtonsMainSizer->addWidget(arcButtonsFrame);

	auto arcButtonsSizer = Mge::createSizer(SizerType::VERTICAL);
	arcButtonsFrame->addWidget(arcButtonsSizer);
	arcButtonsFrame->setColor(Mge::Color::INVISIBLE);
	arcButtonsFrame->setBorder(BorderSide::Left, 3);
	createTitleText(arcButtonsSizer, L"Arc MGE buttons");
}

void MainScreen::makePngButtons()
{
	_ASSERT(m_mainSizer);
	if (!m_mainSizer)
		return;

	auto pngButtonsMainSizer = Mge::createSizer(SizerType::VERTICAL);
	m_mainSizer->addWidget(pngButtonsMainSizer);
	auto pngButtonsFrame = Mge::createFrame();
	pngButtonsMainSizer->addWidget(pngButtonsFrame);

	auto pngButtonsSizer = Mge::createSizer(SizerType::VERTICAL);
	pngButtonsFrame->addWidget(pngButtonsSizer);
	pngButtonsFrame->setColor(MgeColor(230,230,230));
	pngButtonsFrame->setBorder(BorderSide::Left, 3);
	createTitleText(pngButtonsSizer, L"Image buttons (simple)");

	auto makeSpacing = [&](int maxHeight_pxls)
		{
			auto spacing = Mge::createFrame();
			spacing->setMaxSize(ISize(MAX_WIDGET_SIZE_PXLS, maxHeight_pxls));
			spacing->setColor(Mge::Color::INVISIBLE); //transparent
			pngButtonsSizer->addWidget(spacing);
		};

	//PNG button: "Buttons/btn_<variant>_<state>.png"; "normal" is the default look, "hover" is shown under the mouse cursor,
	//"disabled" after setIsDisabled(true); "pressed" serves as the active (selected) look, there is no pressed state yet
	auto makeImageButton = [&](const std::string& text, const std::string& variant, VoidCallback onClick)
		{
			const std::wstring imageName = L"btn_" + Mge::fromUTF8(variant);
			const std::filesystem::path buttonFolder = std::filesystem::path(MgeImage::getDefaultImageFolder()) / L"Buttons";
			auto texture = [&](const std::wstring& state)
				{
					return TextureId((buttonFolder / (imageName + L"_" + state + L".png")).wstring());
				};

			auto button = Mge::createButton(FPoint(),
				MgeImage::loadImageFromDefaultFolder(L"Buttons\\" + imageName + L"_normal", GraphicItemLayer::GUI_LAYER),
				texture(L"hover"), texture(L"pressed") /*active*/, texture(L"disabled"), texture(L"pressed") /*active hovered*/);
			button->setButtonTextColors(WHITE_TEXT_COLOR, WHITE_TEXT_COLOR, DISABLED_LABEL_COLOR, WHITE_TEXT_COLOR, WHITE_TEXT_COLOR);
			button->setButtonText(text, BUTTON_FONT_SIZE_PXLS, GuiAlign::MiddleCenter); //text z position is above the default (image) z position
			button->setOnLMBClick(onClick);
			button->setAlignment(GuiAlign::MiddleCenter);
			const ISize buttonSize = button->getSize();

			//vertical sizer stretches its children to the full width -> the button sits centred in a transparent holder,
			//so the PNG keeps its original size
			auto holder = Mge::createFrame();
			holder->setColor(Mge::Color::INVISIBLE); //transparent
			holder->setMinSize(ISize(buttonSize.width, buttonSize.height));
			holder->setMaxSize(ISize(MAX_WIDGET_SIZE_PXLS, buttonSize.height));
			holder->addWidget(button);
			pngButtonsSizer->addWidget(holder);
		};

	//Buttons, vertically centred by the flexible spacings above and below them
	makeSpacing(BUTTON_SPACING_PXLS);
	makeImageButton("About MGE", "primary", []() { /* About button click handler */ });
	makeSpacing(BUTTON_SPACING_PXLS);
	makeImageButton("About author", "secondary", []() { /* About button click handler */ });
	makeSpacing(BUTTON_SPACING_PXLS);
	makeImageButton("Contact", "secondary", []() { /* Contact button click handler */ });
	makeSpacing(BUTTON_SPACING_PXLS);
	makeImageButton("Exit app", "danger", [this]() { clickOnExitButton(); });
	makeSpacing(MAX_WIDGET_SIZE_PXLS);
}

void MainScreen::createTitleText(Mge::Widget parent, std::wstring text)
{
	_ASSERT(parent);
	if (!parent)
		return;
	auto emptyPaddingFrame = Mge::createFrame();
	emptyPaddingFrame->setMinSize(ISize(1, 10));
	emptyPaddingFrame->setMaxSize(ISize(9999,10));
	emptyPaddingFrame->setColor(Mge::Color::INVISIBLE);
	parent->addWidget(emptyPaddingFrame);
	auto textFrame = Mge::createTextFrame(FPoint(), ISize(1, 1), std::move(text), 30);
	textFrame->setTextsAlign(GuiAlign::TopCenter);
	parent->addWidget(textFrame);
}
