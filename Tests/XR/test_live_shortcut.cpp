#include "UserInterface/EventFilter.hpp"
#include "UserInterface/LiveVrShortcut.hpp"
#include "LiveModeRequest.hpp"
#include <QApplication>
#include <QMainWindow>
#include <QDialog>
#include <QLineEdit>
#include <QVBoxLayout>
#include <QWindow>
#include <QtTest/QTest>
#include <cassert>
#include <iostream>

int main(int argc,char**argv){
    QApplication app(argc,argv);
    QMainWindow window;
    auto*central=new QWidget(&window);
    auto*layout=new QVBoxLayout(central);
    auto*native=new QWindow();
    auto*container=QWidget::createWindowContainer(native,central);
    container->setFocusPolicy(Qt::StrongFocus);
    layout->addWidget(container);
    auto*edit=new QLineEdit(central);layout->addWidget(edit);
    window.setCentralWidget(central);
    UserInterface::EventFilter legacy(&window);
    window.installEventFilter(&legacy);native->installEventFilter(&legacy);
    int legacyTab=0;
    QObject::connect(&legacy,&UserInterface::EventFilter::on_EventFilter_KeyPressed,
        [&](QKeyEvent*key){if(key->key()==Qt::Key_Tab)++legacyTab;});
    window.show();window.activateWindow();
    assert(QTest::qWaitForWindowActive(&window,2000));container->setFocus();
    QTest::keyClick(container,Qt::Key_Tab);
    assert(legacyTab==0); // Container navigation swallowed the previous route.
    int toggles=0;
    auto*action=UserInterface::InstallLiveVrShortcut(&window,[&]{++toggles;rmgxr::live_mode::ToggleVr();});
    rmgxr::live_mode::active=2;
    container->setFocus();QTest::keyClick(container,Qt::Key_Tab);
    assert(toggles==1&&rmgxr::live_mode::Take()==0);
    rmgxr::live_mode::active=0;
    container->setFocus();QTest::keyClick(container,Qt::Key_Tab);
    assert(toggles==2&&rmgxr::live_mode::Take()==2);
    // Real rendering uses an embedded native QWindow as well as its container.
    rmgxr::live_mode::active=2;
    QTest::keyClick(native,Qt::Key_Tab);
    assert(toggles==3&&rmgxr::live_mode::Take()==0);
    rmgxr::live_mode::active=0;
    QTest::keyClick(native,Qt::Key_Tab);
    assert(toggles==4&&rmgxr::live_mode::Take()==2);
    QKeyEvent repeat(QEvent::KeyPress,Qt::Key_Tab,Qt::NoModifier,QString(),true,1);
    QApplication::sendEvent(container,&repeat);assert(toggles==4);
    QTest::keyClick(container,Qt::Key_Tab,Qt::ShiftModifier);assert(toggles==4);
    action->setEnabled(false);QTest::keyClick(edit,Qt::Key_Tab);assert(toggles==4);
    action->setEnabled(true);
    QDialog dialog(&window);auto*form=new QVBoxLayout(&dialog);
    auto*field=new QLineEdit(&dialog);form->addWidget(field);form->addWidget(new QLineEdit(&dialog));
    dialog.setModal(true);dialog.show();dialog.activateWindow();
    assert(QTest::qWaitForWindowActive(&dialog,2000));field->setFocus();
    QTest::keyClick(field,Qt::Key_Tab);assert(toggles==4);
    assert(rmgxr::live_mode::Take()==-1);
    dialog.close();window.activateWindow();
    assert(QTest::qWaitForWindowActive(&window,2000));container->setFocus();
    // No rendering tick between the two events. The second event must
    // reverse the pending switch and preserve the selected 2D screen mode.
    rmgxr::live_mode::active=1;
    QTest::keyClick(container,Qt::Key_Tab);
    QTest::keyClick(container,Qt::Key_Tab);
    assert(toggles==6&&rmgxr::live_mode::Take()==1&&rmgxr::live_mode::Take()==-1);
    std::cout<<"Tab shortcut PASS: old container route reproduced; VR/Flat key dispatch, repeat suppression, disabled state, settings-dialog focus and rapid toggle after closing\n";
}
