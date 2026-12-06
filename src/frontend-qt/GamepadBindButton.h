#pragma once
#include <QElapsedTimer>
#include <QPushButton>
#include <functional>

#include "frontend-common/GamepadControl.h"

class QTimer;

// Botão que captura o próximo controle pressionado no gamepad (Esc cancela, Delete limpa)
class GamepadBindButton : public QPushButton
{
    Q_OBJECT

    public:
        using StateSource = std::function<GamepadState()>;   // Controles pressionados agora

        explicit GamepadBindButton(StateSource source, QWidget* parent = nullptr);

        GamepadControl control() const { return bound; }
        void setControl(GamepadControl control);

    signals:
        void controlChanged(GamepadControl control);

    protected:
        void keyPressEvent(QKeyEvent* event) override;
        void focusOutEvent(QFocusEvent* event) override;

    private:
        void startCapture();
        void stopCapture();
        void checkState();

        StateSource    source;
        QTimer*        timer;
        QElapsedTimer  elapsed;
        GamepadState   ignored = 0;    // Já pressionados quando a captura começou
        GamepadControl bound = GamepadControl::None;
        bool           capturing = false;
};
