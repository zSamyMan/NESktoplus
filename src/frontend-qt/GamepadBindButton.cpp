#include "frontend-qt/GamepadBindButton.h"
#include "frontend-qt/AppSettings.h"

#include <QKeyEvent>
#include <QTimer>

namespace
{
    constexpr int POLL_MS    = 16;
    constexpr int TIMEOUT_MS = 5000;
}

GamepadBindButton::GamepadBindButton(StateSource stateSource, QWidget* parent)
    : QPushButton(parent)
    , source(std::move(stateSource))
    , timer(new QTimer(this))
{
    setMinimumWidth(180);
    timer->setInterval(POLL_MS);
    connect(timer, &QTimer::timeout, this, &GamepadBindButton::checkState);
    connect(this, &QPushButton::clicked, this, &GamepadBindButton::startCapture);
    setControl(GamepadControl::None);
}

void GamepadBindButton::setControl(GamepadControl control)
{
    bound = control;
    setText(AppSettings::gamepadControlName(control));
}

void GamepadBindButton::startCapture()
{
    if (!source) return;
    capturing = true;
    ignored = source();
    elapsed.start();
    timer->start();
    setText("Pressione no gamepad...");
}

void GamepadBindButton::stopCapture()
{
    capturing = false;
    timer->stop();
    setText(AppSettings::gamepadControlName(bound));
}

// Associa o primeiro controle pressionado depois do início da captura
void GamepadBindButton::checkState()
{
    const GamepadState now = source();
    ignored &= now;                         // Os que foram soltos voltam a valer
    const GamepadControl pressed = GamepadControls::first(now & ~ignored);

    if (pressed != GamepadControl::None)
    {
        bound = pressed;
        stopCapture();
        emit controlChanged(bound);
    }
    else if (elapsed.elapsed() > TIMEOUT_MS)
        stopCapture();
}

void GamepadBindButton::keyPressEvent(QKeyEvent* event)
{
    if (!capturing)
    {
        if (event->key() == Qt::Key_Delete)
        {
            setControl(GamepadControl::None);
            emit controlChanged(bound);
            return;
        }
        QPushButton::keyPressEvent(event);
        return;
    }

    if (event->key() == Qt::Key_Delete)
    {
        bound = GamepadControl::None;
        stopCapture();
        emit controlChanged(bound);
    }
    else if (event->key() == Qt::Key_Escape)
        stopCapture();
}

void GamepadBindButton::focusOutEvent(QFocusEvent* event)
{
    if (capturing) stopCapture();
    QPushButton::focusOutEvent(event);
}
