#include "GuiApp.h"

int main() {
    gui::GuiApp app;
    if (!app.init()) {
        return 1;
    }
    return app.run();
}
