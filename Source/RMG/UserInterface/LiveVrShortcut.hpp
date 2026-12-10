#pragma once
#include <QAction>
#include <QKeySequence>
#include <QWidget>
#include <functional>
#include <utility>

namespace UserInterface {
inline QAction* InstallLiveVrShortcut(QWidget* window, std::function<void()> toggle) {
    auto* action=new QAction(QObject::tr("Switch VR / Flat"),window);
    action->setObjectName("action_XR_ToggleVrFlat");
    action->setShortcut(QKeySequence(Qt::Key_Tab));
    action->setShortcutContext(Qt::WindowShortcut);
    action->setAutoRepeat(false);
    window->addAction(action);
    QObject::connect(action,&QAction::triggered,window,std::move(toggle));
    return action;
}
}
