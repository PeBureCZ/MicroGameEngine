#pragma once

#include "MgeScreen.h"

#include <memory>
#include <string>

class MgeWindow;
class MgeSizer;

class MainScreen : public MgeScreen
{
public:
	MainScreen() = default;

	void onInitialize() override;

private:
	void clickOnExitButton();
	void onResize(const ISize& newSize);

	void makeSimpleGui();
	void makeArcButtons();
	void makePngButtons();

	void createTitleText(Mge::Widget parent, std::wstring text);

	std::shared_ptr<MgeWindow> m_window;
	std::shared_ptr<MgeSizer> m_mainSizer;
	Mge::Frame m_mainFrame;

};

