#include "frontend-qt/KeyBindButton.h"
#include "frontend-qt/AppSettings.h"

#include <QKeyEvent>

KeyBindButton::KeyBindButton(QWidget* parent)
    : QPushButton(parent)
{
    setMinimumWidth(140);
    connect(this, &QPushButton::clicked, this, &KeyBindButton::startCapture);
    setKey(0);
}

void KeyBindButton::setKey(int key)
{
    boundKey = key;
    setText(AppSettings::keyName(key));
}

void KeyBindButton::startCapture()
{
    capturing = true;
    setText("Pressione uma tecla...");
    grabKeyboard();
}

void KeyBindButton::stopCapture()
{
    capturing = false;
    releaseKeyboard();
    setText(AppSettings::keyName(boundKey));
}

void KeyBindButton::keyPressEvent(QKeyEvent* event)
{
    if (!capturing)
    {
        QPushButton::keyPressEvent(event);
        return;
    }

    if (event->key() == Qt::Key_Delete)       boundKey = 0;
    else if (event->key() != Qt::Key_Escape)  boundKey = event->key();
    stopCapture();
    emit keyChanged(boundKey);
}

void KeyBindButton::focusOutEvent(QFocusEvent* event)
{
    if (capturing) stopCapture();
    QPushButton::focusOutEvent(event);
}
