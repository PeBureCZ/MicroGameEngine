#include <memory>

#include "HelloApp.h"

int main()
{
    auto app = std::make_shared<HelloApp>();
    app->runApp();
    return 0;
}
