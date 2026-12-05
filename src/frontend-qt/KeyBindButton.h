#pragma once
#include <QPushButton>

// Botão que captura a próxima tecla pressionada (Esc cancela, Delete limpa)
class KeyBindButton : public QPushButton
{
    Q_OBJECT

    public:
        explicit KeyBindButton(QWidget* parent = nullptr);

        int  key() const { return boundKey; }
        void setKey(int key);

    signals:
        void keyChanged(int key);

    protected:
        void keyPressEvent(QKeyEvent* event) override;
        void focusOutEvent(QFocusEvent* event) override;

    private:
        void startCapture();
        void stopCapture();

        int  boundKey = 0;
        bool capturing = false;
};
