#pragma once

#include <QWidget>
#include <QString>
#include <QPixmap>

class QLineEdit;
class QComboBox;
class QPushButton;
class QLabel;

class MainMenuWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MainMenuWidget(QWidget* parent = nullptr);

signals:
    void startGameRequested(
        const QString& playerName,
        int avatarIndex,
        int difficulty
    );

private:
    QLineEdit* nameInput;
    QComboBox* difficultyInput;
    QLabel* selectedAvatarPreview;

    QList<QPushButton*> avatarButtons;
    QList<QString> avatarPaths;
    QList<QString> avatarFallbacks;

    int selectedAvatar;

    void selectAvatar(int index);
    void updateAvatarSelection();
    void startGame();
};

