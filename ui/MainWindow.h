// ===========================================================================
// MainWindow.h -- SUPPLIED scaffold. You may extend it; you should not need to.
//
// The window knows about EnginePort and nothing else from your engine. If you
// find yourself adding #include "dungeon_delve.h" here, stop: that is the line
// this build is about, and crossing it is the thing UI.md asks you to describe
// resisting.
// ===========================================================================
#ifndef DD_MAIN_WINDOW_H
#define DD_MAIN_WINDOW_H

#include <QWidget>

#include "dd_ui_port.h"

class QLabel;
class QVBoxLayout;

namespace dd::ui {

class MainWindow : public QWidget {
    Q_OBJECT

public:
    // The window borrows the port; it does not own it and must not outlive it.
    explicit MainWindow(EnginePort& port, QWidget* parent = nullptr);

public slots:
    // Re-reads everything from the port. The view refreshes from state; it
    // does not try to track what changed. That is the turn loop the build
    // page asks for: "user action triggers an engine turn, view refreshes
    // from state."
    void refresh();

private:
    void buildAbilityBar(QVBoxLayout* into);

    EnginePort&  port_;
    QVBoxLayout* party_rows_   = nullptr;
    QVBoxLayout* foe_rows_     = nullptr;
    QLabel*      status_       = nullptr;
};

}  // namespace dd::ui

#endif  // DD_MAIN_WINDOW_H
