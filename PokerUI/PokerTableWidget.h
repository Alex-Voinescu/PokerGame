#pragma once

#include <QWidget>
#include <QString>

class QPushButton;
class QPaintEvent;
class QResizeEvent;

class PokerTableWidget : public QWidget
{
    Q_OBJECT

public:
    explicit PokerTableWidget(
        const QString& playerName,
        int avatarIndex,
        int difficulty,
        QWidget* parent = nullptr
    );

signals:
    void homeRequested();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    QString playerName;
    int avatarIndex;
    int difficulty;

    QString statusText;

    QPushButton* homeButton;
    QPushButton* foldButton;
    QPushButton* callButton;
    QPushButton* raiseButton;

    void setupButtons();
};
