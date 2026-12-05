#pragma once
#include <QIcon>
#include <QString>
#include <QWidget>

#include "frontend-qt/AppSettings.h"

// Contrato de uma página da janela de configurações
class SettingsPage : public QWidget
{
    public:
        using QWidget::QWidget;

        virtual QString title() const = 0;
        virtual QIcon   icon() const = 0;

        virtual void load(const AppSettings::Values& values) = 0;   // Valores -> controles
        virtual void save(AppSettings::Values& values) const = 0;   // Controles -> valores
};
