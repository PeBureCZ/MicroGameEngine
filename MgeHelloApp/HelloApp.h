#pragma once
#include <memory>

#include "BaseApp.h"
#include "MlEvent.h"

class MainScreen;

class HelloApp : public BaseApp
{
public:
    HelloApp();
    ~HelloApp() = default;

    HelloApp(const HelloApp&) = delete;
    HelloApp(HelloApp&&) = delete;
    HelloApp operator=(const HelloApp&) = delete;
    HelloApp operator=(HelloApp&&) = delete;

protected:

#ifdef _DEBUG
    //used for debug testing only
    void onAppTick(double deltaTime) override;
#endif //_DEBUG

private:

    void CreateMainScreen();

    std::shared_ptr<MainScreen> mainScreen;
};

