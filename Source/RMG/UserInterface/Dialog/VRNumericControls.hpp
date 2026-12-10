#pragma once
#include <QDoubleSpinBox>
#include <QSlider>
#include <QSignalBlocker>
#include <QVariant>
#include <cmath>
#include <QToolButton>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QTimer>
namespace VRNumericControls {
inline void SyncReset(QSlider*slider){if(auto*button=qobject_cast<QToolButton*>(slider->property("rmgxrResetButton").value<QObject*>())){button->setVisible(slider->value()!=slider->property("rmgxrDefaultValue").toInt());button->setEnabled(slider->isEnabledTo(button->parentWidget()));}}

inline void Value(QDoubleSpinBox*editor,double value){const QSignalBlocker blocked(editor);editor->setValue(value);}
inline void Bind(QObject*owner,QSlider*slider,QDoubleSpinBox*editor,double ticks,int decimals,const QString&suffix){
 editor->setDecimals(decimals);editor->setRange(slider->minimum()/ticks,slider->maximum()/ticks);
 editor->setSingleStep(1);editor->setSuffix(suffix);editor->setKeyboardTracking(false);editor->setAccelerated(false);
 editor->setToolTip(QObject::tr("Type a value and press Enter. Arrow buttons and sliders update live."));
 editor->setProperty("rmgxrSlider",QVariant::fromValue(static_cast<QObject*>(slider)));
 slider->setSingleStep(int(std::lround(ticks)));slider->setPageStep(slider->singleStep());
 Value(editor,slider->value()/ticks);
 QObject::connect(slider,&QSlider::valueChanged,owner,[=](int value){Value(editor,value/ticks);});
 QObject::connect(editor,qOverload<double>(&QDoubleSpinBox::valueChanged),owner,[=](double value){slider->setValue(int(std::lround(value*ticks)));if(std::abs(editor->value()-slider->value()/ticks)>1e-9)Value(editor,slider->value()/ticks);});
 QObject::connect(slider,&QSlider::rangeChanged,owner,[=](int low,int high){const QSignalBlocker blocked(editor);editor->setRange(low/ticks,high/ticks);editor->setValue(slider->value()/ticks);});
}
inline void ResetButton(QObject*owner,QSlider*slider,int defaultValue){
 auto*parent=slider->parentWidget();auto*layout=parent?parent->layout():nullptr;if(!layout||slider->property("rmgxrReset").isValid())return;
 auto*button=new QToolButton(parent);button->setText(QString::fromUtf8("×"));button->setObjectName(slider->objectName()+"Reset");button->setToolTip(QObject::tr("Restore this control to its default value"));button->setFixedWidth(24);button->setFocusPolicy(Qt::NoFocus);
 slider->setProperty("rmgxrReset",true);slider->setProperty("rmgxrResetButton",QVariant::fromValue(static_cast<QObject*>(button)));slider->setProperty("rmgxrDefaultValue",defaultValue);auto*row=new QWidget(parent);auto*box=new QHBoxLayout(row);box->setContentsMargins(0,0,0,0);
 auto*old=layout->replaceWidget(slider,row);delete old;box->addWidget(slider,1);box->addWidget(button);
 const auto sync=[=]{button->setVisible(slider->value()!=defaultValue);button->setEnabled(slider->isEnabledTo(parent));};
 QObject::connect(button,&QToolButton::clicked,owner,[=]{slider->setValue(defaultValue);});QObject::connect(slider,&QSlider::valueChanged,owner,[=](int){sync();});
 auto*timer=qobject_cast<QTimer*>(owner->property("rmgxrResetTimer").value<QObject*>());if(!timer){timer=new QTimer(owner);timer->setInterval(150);owner->setProperty("rmgxrResetTimer",QVariant::fromValue(static_cast<QObject*>(timer)));timer->start();}QObject::connect(timer,&QTimer::timeout,button,[=]{if(parent->isVisible())sync();});sync();
}
inline QSlider* AddHunterOffset(QObject*owner,QGridLayout*layout,int row,const QString&label,
                                const QString&name,QDoubleSpinBox*editor){
 auto*parent=layout->parentWidget();
 auto*slider=new QSlider(Qt::Horizontal,parent);
 slider->setObjectName(name);
 slider->setRange(-200,200);
 editor->setObjectName(name+QStringLiteral("Value"));
 layout->addWidget(new QLabel(label,parent),row,0);
 layout->addWidget(slider,row,1);
 layout->addWidget(editor,row,2);
 Bind(owner,slider,editor,100,2,QObject::tr(" m"));
 ResetButton(owner,slider,0);
 return slider;
}
inline void SyncEnabled(QObject*root){
 for(auto*editor:root->findChildren<QDoubleSpinBox*>())if(auto*slider=qobject_cast<QSlider*>(editor->property("rmgxrSlider").value<QObject*>()))
  editor->setEnabled(slider->isEnabledTo(slider->parentWidget()));
}
}
