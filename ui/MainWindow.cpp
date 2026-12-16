// ===========================================================================
// MainWindow.cpp -- SUPPLIED scaffold.
//
// Two things in here are worth reading closely, because they are the two
// requirements most often got wrong.
//
// 1. The ability bar is BUILT FROM THE REGISTRY. buildAbilityBar walks
//    port_.abilities() and makes one button per entry. The string "Cleave"
//    does not appear anywhere in this file, or in any UI file. Add a ninth
//    ability to your registry and a ninth button appears with no edit here.
//
// 2. Each button is CONNECTED TWICE. One connection performs the engine turn;
//    the other refreshes the view. Qt calls both, in connection order, from
//    one clicked() signal. That is the same mechanism Concept Lab 7 asks you
//    to demonstrate, and it is why the turn loop needs no manual "now update
//    the screen" call at each call site.
// ===========================================================================
#include "MainWindow.h"

#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayoutItem>
#include <QPushButton>
#include <QString>
#include <QVBoxLayout>

#include <vector>

namespace dd::ui {

namespace {

// Remove and delete every widget in a layout, so refresh() can rebuild rows
// without leaking them. Qt deletes child widgets with their parent, but these
// rows outlive many refreshes, so they are cleared explicitly.
void clear_layout(QVBoxLayout* layout)
{
    if (layout == nullptr) return;
    while (QLayoutItem* item = layout->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->setParent(nullptr);
            delete w;
        }
        delete item;
    }
}

QString unit_line(const UnitView& u)
{
    return QString("%1  %2/%3")
        .arg(QString::fromStdString(u.name))
        .arg(u.hp)
        .arg(u.max_hp);
}

}  // namespace

MainWindow::MainWindow(EnginePort& port, QWidget* parent)
    : QWidget(parent), port_(port)
{
    setWindowTitle("Dungeon Delve");

    auto* root = new QVBoxLayout(this);

    // --- the two state views, side by side -------------------------------
    auto* views = new QHBoxLayout();

    auto* party_group = new QGroupBox("Party", this);
    party_rows_ = new QVBoxLayout(party_group);
    views->addWidget(party_group);

    auto* foe_group = new QGroupBox("Encounter", this);
    foe_rows_ = new QVBoxLayout(foe_group);
    views->addWidget(foe_group);

    root->addLayout(views);

    // --- the ability bar, generated from the registry --------------------
    buildAbilityBar(root);

    // --- status ----------------------------------------------------------
    status_ = new QLabel(this);
    status_->setWordWrap(true);
    root->addWidget(status_);

    refresh();
}

void MainWindow::buildAbilityBar(QVBoxLayout* into)
{
    auto* bar_group = new QGroupBox("Abilities", this);
    auto* bar = new QHBoxLayout(bar_group);

    const std::vector<AbilityView> abilities = port_.abilities();

    if (abilities.empty()) {
        // An empty registry is a real state and the window says so rather than
        // showing a blank bar, which would look like a UI bug.
        bar->addWidget(new QLabel("no abilities registered", bar_group));
    }

    for (const AbilityView& ability : abilities) {
        auto* button = new QPushButton(QString::fromStdString(ability.label),
                                      bar_group);
        button->setToolTip(ability.hostile ? "targets the encounter"
                                           : "targets your party");

        const int id = ability.id;

        // Connection one: perform the engine turn.
        connect(button, &QPushButton::clicked, this,
                [this, id]() { port_.perform(id); });

        // Connection two: refresh the view from state.
        //
        // Both run from the same clicked() signal, in the order they were
        // connected. Splitting them this way is what keeps "do the thing" and
        // "show the thing" from tangling: neither lambda knows about the
        // other, and refresh() has no idea which ability was pressed.
        connect(button, &QPushButton::clicked, this, &MainWindow::refresh);

        bar->addWidget(button);
    }

    into->addWidget(bar_group);
}

void MainWindow::refresh()
{
    clear_layout(party_rows_);
    for (const UnitView& u : port_.party())
        party_rows_->addWidget(new QLabel(unit_line(u)));

    clear_layout(foe_rows_);
    const std::vector<UnitView> foes = port_.encounter();
    if (foes.empty())
        foe_rows_->addWidget(new QLabel("encounter cleared"));
    for (const UnitView& u : foes)
        foe_rows_->addWidget(new QLabel(unit_line(u)));

    if (status_ != nullptr)
        status_->setText(QString::fromStdString(port_.status()));
}

}  // namespace dd::ui
