#include "HelloApp.h"

#include "GlobalFunctions.h"
#include "MgeImage.h"
#include "MgeWidget.h"
#include "MainScreen.h"
#include "version.h"

//BaseApp sets this thread as the main thread; the app name is shown in the window title bar
HelloApp::HelloApp()
    : BaseApp(false /*fullscreen*/, L"MGE Hello World - v:" + Mge::getVersionW())
{
    MgeImage::setDefaultImageFolder(Mge::getExecutableLocation() / L"Assets" / L"Images"); //copied next to the exe by the post-build step
    CreateMainScreen();
    maximizeWindow();
}

#ifdef _DEBUG
void HelloApp::onAppTick(double deltaTime)
{

}
#endif //_DEBUG

void HelloApp::CreateMainScreen()
{
    mainScreen = std::make_shared<MainScreen>();
    setActualScreen(mainScreen);
}
