#pragma once

#include <QtWidgets/QMainWindow>
#include "ui_PokerUI.h"

class PokerUI : public QMainWindow
{
    Q_OBJECT

public:
    PokerUI(QWidget *parent = nullptr);
    ~PokerUI();

private:
    Ui::PokerUIClass ui;

    void showMainMenu();
};

