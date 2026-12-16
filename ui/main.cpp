// ===========================================================================
// main.cpp -- SUPPLIED scaffold.
//
// Eleven lines of real work. The front end's entry point builds your adapter,
// hands it to the window, and runs the event loop. If this file grows, ask
// what is in it that belongs behind the port instead.
// ===========================================================================
#include <QApplication>

#include <memory>

#include "MainWindow.h"
#include "student_adapter.h"

int main(int argc, char** argv)
{
    QApplication app(argc, argv);

    // Your engine, behind the port. See student_adapter.cpp.
    std::unique_ptr<dd::ui::EnginePort> engine = dd::ui::make_student_port();

    dd::ui::MainWindow window(*engine);
    window.resize(560, 320);
    window.show();

    return app.exec();
}
