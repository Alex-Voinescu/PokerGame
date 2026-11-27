#include "PokerTableWidget.h"

#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QPushButton>
#include <QSlider>
#include <QStringList>
#include <QLabel>
#include <QTimer>
#include <QMessageBox>
#include <QPixmap>
#include <QFont>

#include <algorithm>
#include <utility>

PokerTableWidget::PokerTableWidget(
	std::unique_ptr<IGame> game,
	int avatarIndex,
	BotDifficulty difficulty,
	QWidget* parent
)
	: QWidget(parent),
	m_game(std::move(game)),
	m_botTimer(nullptr),
	m_nextHandTimer(nullptr),
	avatarIndex(avatarIndex),
	m_difficulty(difficulty),
	statusText(""),
	homeButton(nullptr),
	foldButton(nullptr),
	callButton(nullptr),
	raiseButton(nullptr),
	allInButton(nullptr),
	raiseSlider(nullptr),
	raiseAmountLabel(nullptr),
	confirmRaiseButton(nullptr),
	cancelRaiseButton(nullptr)
{
	setMinimumSize(1000, 600);

	setStyleSheet(R"(
        QWidget {
            background-color: #064b2c;
            color: #f5e6b3;
            font-family: Georgia;
        }

        QPushButton {
            background-color: #174d35;
            color: white;
            border: 2px solid #c99b35;
            border-radius: 10px;
            padding: 9px 18px;
            font-size: 16px;
            font-weight: bold;
        }

        QPushButton:hover {
            background-color: #28734d;
        }

        QPushButton#foldButton {
            background-color: #a51f1f;
        }

        QPushButton#callButton {
            background-color: #087d32;
        }

        QPushButton#raiseButton {
            background-color: #a87916;
        }

		QPushButton#allInButton {
			background-color: #7d1717;
		}

		QPushButton#allInButton:hover {
			background-color: #a51f1f;
		}

		QPushButton#allInButton:disabled {
			background-color: #3a2929;
			color: #888888;
			border: 2px solid #665050;
		}
    )");

	setupButtons();

	m_botTimer = new QTimer(this);
	m_botTimer->setSingleShot(true);

	connect(
		m_botTimer,
		&QTimer::timeout,
		this,
		&PokerTableWidget::processNextBotTurn
	);

	m_nextHandTimer = new QTimer(this);
	m_nextHandTimer->setSingleShot(true);

	connect(
		m_nextHandTimer,
		&QTimer::timeout,
		this,
		&PokerTableWidget::startNextHand
	);

	if (m_game)
	{
		m_game->addListener(this);

		refreshGameState();

		m_handActive = true;
		m_game->startHand();


		refreshGameState();
		scheduleNextBotTurn();
	}
}

PokerTableWidget::~PokerTableWidget()
{
	if (m_game)
		m_game->removeListener(this);
}

void PokerTableWidget::setupButtons()
{
	homeButton = new QPushButton("⌂ HOME", this);

	foldButton = new QPushButton("FOLD", this);
	callButton = new QPushButton("CHECK / CALL", this);
	raiseButton = new QPushButton("RAISE", this);
	allInButton = new QPushButton("ALL-IN", this);

	raiseSlider = new QSlider(Qt::Horizontal, this);

	raiseAmountLabel = new QLabel(this);
	raiseAmountLabel->setAlignment(Qt::AlignCenter);
	raiseAmountLabel->setStyleSheet(
		"color: #f6d675;"
		"font-family: Georgia;"
		"font-size: 14px;"
		"font-weight: bold;"
	);

	confirmRaiseButton = new QPushButton("CONFIRM", this);
	cancelRaiseButton = new QPushButton("CANCEL", this);

	raiseSlider->hide();
	raiseAmountLabel->hide();
	confirmRaiseButton->hide();
	cancelRaiseButton->hide();
	allInButton->hide();

	foldButton->setObjectName("foldButton");
	callButton->setObjectName("callButton");
	raiseButton->setObjectName("raiseButton");
	allInButton->setObjectName("allInButton");

	connect(homeButton, &QPushButton::clicked,
		this, &PokerTableWidget::homeRequested);


	connect(foldButton, &QPushButton::clicked,
		this, [this]() {
			if (!m_game || m_currentPlayerIndex != 0)
				return;

			m_game->performAction(PlayerAction::Fold);

			refreshGameState();
			scheduleNextBotTurn();
		});

	connect(allInButton, &QPushButton::clicked,
		this, [this]() {
			if (!m_game || m_currentPlayerIndex != 0)
				return;

			m_game->performAction(PlayerAction::AllIn);

			refreshGameState();
			scheduleNextBotTurn();
		});
	connect(callButton, &QPushButton::clicked,
		this, [this]() {
			if (!m_game || m_currentPlayerIndex != 0)
				return;

			const int humanBet = m_game->getHumanPlayerCurrentBetRound();

			if (humanBet == m_currentBet)
				m_game->performAction(PlayerAction::Check);
			else
				m_game->performAction(PlayerAction::Call);

			refreshGameState();
			scheduleNextBotTurn();
		});

	connect(raiseButton, &QPushButton::clicked,
		this, [this]() {
			if (!m_game || m_currentPlayerIndex != 0 || m_players.empty())
				return;

			const int humanBet = m_game->getHumanPlayerCurrentBetRound();
			const int humanChips = m_players[0].chips;
			const int callAmount = m_currentBet - humanBet;

			if (m_currentBet == 0)
			{
				m_pendingBetAction = PlayerAction::Bet;
				m_raiseMinimum = m_game->getMinimumRaiseAmount();
				m_raiseMaximum = std::min(150, humanChips);
			}
			else
			{
				m_pendingBetAction = PlayerAction::Raise;
				m_raiseMinimum = m_game->getMinimumRaiseAmount();
				m_raiseMaximum = std::min(150, humanChips - callAmount);
			}

			if (m_raiseMaximum < m_raiseMinimum)
				return;

			raiseSlider->setRange(m_raiseMinimum, m_raiseMaximum);
			raiseSlider->setValue(m_raiseMinimum);

			raiseAmountLabel->setText(
				QString::number(m_raiseMinimum) + " chips"
			);

			foldButton->hide();
			callButton->hide();
			raiseButton->hide();
			allInButton->hide();

			raiseSlider->show();
			raiseAmountLabel->show();
			confirmRaiseButton->show();
			cancelRaiseButton->show();

		});

	connect(raiseSlider, &QSlider::valueChanged,
		this, [this](int value) {
			raiseAmountLabel->setText(
				QString::number(value) + " chips"
			);
		});

	connect(confirmRaiseButton, &QPushButton::clicked,
		this, [this]() {
			if (!m_game || m_currentPlayerIndex != 0)
				return;

			const int amount = raiseSlider->value();

			m_game->performAction(m_pendingBetAction, amount);

			refreshGameState();
			scheduleNextBotTurn();

			raiseSlider->hide();
			raiseAmountLabel->hide();
			confirmRaiseButton->hide();
			cancelRaiseButton->hide();

			onCurrentPlayerChanged(m_currentPlayerIndex);
		});

	connect(cancelRaiseButton, &QPushButton::clicked,
		this, [this]() {
			raiseSlider->hide();
			raiseAmountLabel->hide();
			confirmRaiseButton->hide();
			cancelRaiseButton->hide();

			onCurrentPlayerChanged(m_currentPlayerIndex);
		});
}

void PokerTableWidget::refreshGameState()
{
	if (!m_game)
		return;

	m_players = m_game->getPlayers();
	m_communityCards = m_game->getCommunityCards();
	m_humanCards = m_game->getHumanPlayerCards();
	m_showdownResult = m_game->getShowdownResult();

	m_pot = m_game->getPot();
	m_currentPlayerIndex = m_game->getCurrentPlayerIndex();
	m_currentBet = m_game->getCurrentBet();

	m_dealerIndex = m_game->getDealerIndex();
	m_smallBlindPlayerIndex = m_game->getSmallBlindPlayerIndex();
	m_bigBlindPlayerIndex = m_game->getBigBlindPlayerIndex();

	m_currentStage = m_game->getCurrentStage();

	update();
}

void PokerTableWidget::scheduleNextBotTurn()
{
	if (!m_game || !m_botTimer || !m_handActive)
		return;

	if (m_currentPlayerIndex < 0 ||
		m_currentPlayerIndex >= static_cast<int>(m_players.size()))
	{
		return;
	}

	if (m_players[m_currentPlayerIndex].type != PlayerType::Bot)
		return;

	m_botTimer->start(1000);
}

void PokerTableWidget::processNextBotTurn()
{
	if (!m_game || !m_handActive)
		return;

	m_game->playNextBotTurn();

	refreshGameState();
	scheduleNextBotTurn();
}

void PokerTableWidget::startNextHand()
{
	if (!m_game)
		return;

	if (m_game->isGameOver())
	{
		m_handActive = false;

		if (m_botTimer)
			m_botTimer->stop();

		refreshGameState();

		bool humanWon = false;

		for (const PlayerInfo& player : m_players)
		{
			if (player.type == PlayerType::Human)
			{
				humanWon = (player.chips > 0);
				break;
			}
		}

		statusText = humanWon ? "YOU WIN!" : "YOU LOST!";

		update();
		return;
	}

	m_handActive = true;

	m_game->startHand();

	refreshGameState();
	scheduleNextBotTurn();
}

QString PokerTableWidget::getRankSymbol(CardRank rank) const
{
	switch (rank)
	{
	case CardRank::Two: return "2";
	case CardRank::Three: return "3";
	case CardRank::Four: return "4";
	case CardRank::Five: return "5";
	case CardRank::Six: return "6";
	case CardRank::Seven: return "7";
	case CardRank::Eight: return "8";
	case CardRank::Nine: return "9";
	case CardRank::Ten: return "10";
	case CardRank::Jack: return "J";
	case CardRank::Queen: return "Q";
	case CardRank::King: return "K";
	case CardRank::Ace: return "A";
	}

	return "?";
}

QString PokerTableWidget::getSuitSymbol(CardSuit suit) const
{
	switch (suit)
	{
	case CardSuit::Hearts: return "♥";
	case CardSuit::Diamonds: return "♦";
	case CardSuit::Clubs: return "♣";
	case CardSuit::Spades: return "♠";
	}

	return "?";
}

QString PokerTableWidget::getHandRankName(HandRank rank) const
{
	switch (rank)
	{
	case HandRank::HighCard:
		return "High Card";

	case HandRank::OnePair:
		return "One Pair";

	case HandRank::TwoPair:
		return "Two Pair";

	case HandRank::ThreeOfAKind:
		return "Three of a Kind";

	case HandRank::Straight:
		return "Straight";

	case HandRank::Flush:
		return "Flush";

	case HandRank::FullHouse:
		return "Full House";

	case HandRank::FourOfAKind:
		return "Four of a Kind";

	case HandRank::StraightFlush:
		return "Straight Flush";

	case HandRank::RoyalFlush:
		return "Royal Flush";
	}

	return "Unknown";
}


void PokerTableWidget::resizeEvent(QResizeEvent* event)
{
	QWidget::resizeEvent(event);

	const int buttonY = height() - 60;

	homeButton->setGeometry(
		25, 20, 130, 42
	);


	const int totalWidth = 140 + 25 + 180 + 25 + 140 + 15 + 120;
	const int startX = (width() - totalWidth) / 2;

	foldButton->setGeometry(
		startX, buttonY, 140, 45
	);

	callButton->setGeometry(
		startX + 165, buttonY, 180, 45
	);

	raiseButton->setGeometry(
		startX + 370, buttonY, 140, 45
	);

	allInButton->setGeometry(
		startX + 525, buttonY, 120, 45
	);

	const double scaleX = width() / 1000.0;
	const double scaleY = height() / 760.0;

	raiseAmountLabel->setGeometry(
		580 * scaleX, 620 * scaleY,
		320 * scaleX, 25 * scaleY
	);

	raiseSlider->setGeometry(
		580 * scaleX, 650 * scaleY,
		320 * scaleX, 30 * scaleY
	);

	confirmRaiseButton->setGeometry(
		startX + 90, buttonY, 140, 45
	);

	cancelRaiseButton->setGeometry(
		startX + 255, buttonY, 140, 45
	);
}

void PokerTableWidget::onPlayerAction(
	int playerIndex,
	PlayerAction action,
	int amount)
{
	if (playerIndex < 0 || playerIndex >= static_cast<int>(m_players.size()))
		return;

	const QString playerName =
		QString::fromStdString(m_players[playerIndex].name);

	switch (action)
	{
	case PlayerAction::Fold:
		statusText = playerName + " folded.";
		break;

	case PlayerAction::Check:
		statusText = playerName + " checked.";
		break;

	case PlayerAction::Call:
		statusText = playerName + " called " + QString::number(amount) + ".";
		break;

	case PlayerAction::Bet:
		statusText = playerName + " bet " + QString::number(amount) + ".";
		break;

	case PlayerAction::Raise:
		statusText = playerName + " raised to " + QString::number(amount) + ".";
		break;

	case PlayerAction::AllIn:
		statusText = playerName + " went all-in.";
		break;
	}

	update();
}

void PokerTableWidget::onStageChanged(GameStage stage)
{
	m_currentStage = stage;
	update();
}

void PokerTableWidget::onCommunityCardsDealt(const std::vector<Card>& cards)
{
	m_communityCards.insert(
		m_communityCards.end(),
		cards.begin(),
		cards.end()
	);

	update();
}

void PokerTableWidget::onPotUpdated(int pot)
{
	m_pot = pot;
	update();
}

void PokerTableWidget::onCurrentPlayerChanged(int playerIndex)
{
	m_currentPlayerIndex = playerIndex;

	const bool isHumanTurn = m_handActive && (playerIndex == 0);

	const bool canAllIn =
		isHumanTurn && !m_players.empty() && m_players[0].chips > 0;

	foldButton->setVisible(isHumanTurn);
	callButton->setVisible(isHumanTurn);
	raiseButton->setVisible(isHumanTurn);
	allInButton->setVisible(isHumanTurn);

	foldButton->setEnabled(isHumanTurn);
	callButton->setEnabled(isHumanTurn);
	raiseButton->setEnabled(isHumanTurn);
	allInButton->setEnabled(canAllIn);

	update();
}

void PokerTableWidget::onHandEnded()
{
	m_handActive = false;

	if (m_botTimer)
		m_botTimer->stop();

	foldButton->setEnabled(false);
	callButton->setEnabled(false);
	raiseButton->setEnabled(false);
	allInButton->setEnabled(false);

	foldButton->hide();
	callButton->hide();
	raiseButton->hide();
	allInButton->hide();

	raiseSlider->hide();
	raiseAmountLabel->hide();
	confirmRaiseButton->hide();
	cancelRaiseButton->hide();

	//Refresh the final game state.
	refreshGameState();

	//Showdown: determine the winner of each pot.
	if (m_showdownResult.has_value())
	{
		QStringList potResults;

		for (int i = 0; i < static_cast<int>(m_showdownResult->pots.size()); ++i)
		{
			const PotResult& pot = m_showdownResult->pots[i];

			QStringList winnerNames;

			for (int winnerIndex : pot.winners)
			{
				if (winnerIndex < 0 ||
					winnerIndex >= static_cast<int>(m_players.size()))
				{
					continue;
				}

				winnerNames.append(
					QString::fromStdString(
						m_players[winnerIndex].name
					)
				);
			}

			if (winnerNames.isEmpty())
				continue;

			const QString potName = (i == 0)
				? "Main pot"
				: QString("Side pot %1").arg(i);

			if (winnerNames.size() == 1)
			{
				const int winnerIndex = pot.winners[0];

				QString handRank;

				for (const ShowdownPlayerResult& result :
					m_showdownResult->players)
				{
					if (result.playerIndex == winnerIndex)
					{
						handRank = getHandRankName(result.handResult.rank);
						break;
					}
				}

				QString shortPotName = (i == 0)
					? "Main"
					: QString("Side %1").arg(i);

				QString message = QString("%1: %2 +%3")
					.arg(shortPotName)
					.arg(winnerNames[0])
					.arg(pot.amount);

				if (!handRank.isEmpty())
					message += " (" + handRank + ")";

				potResults.append(message);
			}
			else
			{
				QStringList winnerDetails;

				for (int winnerIndex : pot.winners)
				{
					if (winnerIndex < 0 ||
						winnerIndex >= static_cast<int>(m_players.size()))
					{
						continue;
					}

					QString winnerName = QString::fromStdString(
						m_players[winnerIndex].name
					);

					QString handRank;

					for (const ShowdownPlayerResult& result :
						m_showdownResult->players)
					{
						if (result.playerIndex == winnerIndex)
						{
							handRank = getHandRankName(result.handResult.rank);
							break;
						}
					}

					if (!handRank.isEmpty())
						winnerName += " (" + handRank + ")";

					winnerDetails.append(winnerName);
				}

				QString shortPotName = (i == 0)
					? "Main"
					: QString("Side %1").arg(i);

				potResults.append(
					QString("%1: %2 split %3")
					.arg(shortPotName)
					.arg(winnerDetails.join(" & "))
					.arg(pot.amount)
				);
			}
		}

		statusText = potResults.isEmpty()
			? "Showdown ended!"
			: potResults.join("\n");
	}
	//Fold win: no showdown took place.
	else
	{
		for (const PlayerInfo& player : m_players)
		{
			if (player.status != PlayerStatus::Folded &&
				player.status != PlayerStatus::Eliminated)
			{
				statusText = QString("%1 wins! Everyone else folded.")
					.arg(QString::fromStdString(player.name));

				break;
			}
		}
	}

	update();

	//Wait 4 seconds before starting the next hand.
	m_nextHandTimer->start(4000);
}

void PokerTableWidget::onPlayerChipsUpdated(int playerIndex, int chips)
{
	if (playerIndex < 0 || playerIndex >= static_cast<int>(m_players.size()))
		return;

	m_players[playerIndex].chips = chips;
	update();
}

void PokerTableWidget::onShowdown()
{
	statusText = "Showdown!";
	refreshGameState();
}

void PokerTableWidget::paintEvent(QPaintEvent* event)
{
	Q_UNUSED(event);

	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setRenderHint(QPainter::SmoothPixmapTransform);

	painter.scale(width() / 1000.0, height() / 760.0);

	painter.fillRect(0, 0, 1000, 760, QColor("#064b2c"));

	painter.setPen(QColor("#f6d675"));
	painter.setFont(QFont("Georgia", 22, QFont::Bold));
	painter.drawText(QRect(0, 12, 1000, 45),
		Qt::AlignCenter, "TEXAS HOLD'EM");

	painter.setPen(QPen(QColor("#c99b35"), 9));
	painter.setBrush(QColor("#073d26"));
	painter.drawEllipse(QRectF(75, 85, 850, 555));

	painter.setPen(QPen(QColor("#b88a2d"), 3));
	painter.setBrush(QColor("#12643b"));
	painter.drawEllipse(QRectF(91, 101, 818, 523));

	painter.setPen(QPen(QColor("#65a477"), 2, Qt::DashLine));
	painter.setBrush(Qt::NoBrush);
	painter.drawEllipse(QRectF(115, 125, 770, 475));

	auto drawAvatar = [&](int index, int centerX, int centerY, int size, bool faded)
		{
			const QString path = QString(":/avatars/avatar_%1.png")
				.arg(index + 1, 2, 10, QChar('0'));

			QPixmap pixmap(path);

			painter.save();

			QPainterPath clip;
			clip.addEllipse(
				centerX - size / 2,
				centerY - size / 2,
				size,
				size
			);

			painter.setClipPath(clip);

			if (!pixmap.isNull())
			{
				painter.drawPixmap(
					QRect(centerX - size / 2, centerY - size / 2,
						size, size),
					pixmap
				);
			}
			else
			{
				painter.fillPath(clip, QColor("#174d35"));
			}

			//Fade the avatar for Folded and Eliminated players.
			if (faded)
			{
				painter.fillPath(clip, QColor(0, 0, 0, 130));
			}

			painter.restore();

			painter.setPen(QPen(QColor("#e7c45d"), 3));
			painter.setBrush(Qt::NoBrush);
			painter.drawEllipse(
				centerX - size / 2,
				centerY - size / 2,
				size,
				size
			);
		};

	auto drawPlayer = [&](int index,
		const QString& name,
		const QString& chips,
		const QString& handRank,
		int x,
		int y,
		bool isHuman,
		bool active,
		PlayerStatus status,
		bool isDealer,
		bool isSmallBlind,
		bool isBigBlind)
		{
			const int avatarSize = isHuman ? 78 : 66;

			if (active)
			{
				painter.setPen(QPen(QColor("#ffe36b"), 3));
				painter.setBrush(Qt::NoBrush);
				painter.drawEllipse(
					x - avatarSize / 2 - 6,
					y - avatarSize / 2 - 6,
					avatarSize + 12,
					avatarSize + 12
				);
			}

			//Folded and Eliminated players have faded avatars.
			const bool faded =
				status == PlayerStatus::Folded ||
				status == PlayerStatus::Eliminated;

			drawAvatar(index, x, y, avatarSize, faded);

			//Draw dealer and blind indicators.
			QString positionLabel;

			if (isDealer)
				positionLabel += "D";

			if (isSmallBlind)
				positionLabel += positionLabel.isEmpty() ? "SB" : "/SB";

			if (isBigBlind)
				positionLabel += positionLabel.isEmpty() ? "BB" : "/BB";

			if (!positionLabel.isEmpty())
			{
				const int badgeWidth = positionLabel.length() > 2 ? 48 : 34;

				QRectF positionBadge(
					x + avatarSize / 2 - 5,
					y - avatarSize / 2 + 5,
					badgeWidth,
					21
				);

				painter.setPen(QPen(QColor("#f6d675"), 2));
				painter.setBrush(QColor("#173c2a"));
				painter.drawRoundedRect(positionBadge, 7, 7);

				painter.setPen(QColor("#f6d675"));
				painter.setFont(QFont("Georgia", 9, QFont::Bold));
				painter.drawText(positionBadge, Qt::AlignCenter, positionLabel);
			}
			
			
			
			if (status == PlayerStatus::AllIn)
			{
				const int badgeX = isHuman ? x + 5 : x - 38;
				const int badgeY = y - avatarSize / 2 - (isHuman ? 58 : 28);

				QRectF allInBadge(
					badgeX,
					badgeY,
					76,
					21
				);

				painter.setPen(QPen(QColor("#ffb74d"), 2));
				painter.setBrush(QColor("#573719"));
				painter.drawRoundedRect(allInBadge, 7, 7);

				painter.setPen(QColor("#ffb74d"));
				painter.setFont(QFont("Georgia", 9, QFont::Bold));
				painter.drawText(
					allInBadge,
					Qt::AlignCenter,
					"ALL-IN"
				);
			}

			QRectF plaque(x - 82, y + avatarSize / 2 + 5, 164, 75);

			painter.setPen(QPen(QColor("#e7c45d"), 2));
			painter.setBrush(QColor("#172d24"));
			painter.drawRoundedRect(plaque, 10, 10);

			painter.setPen(Qt::white);
			painter.setFont(QFont("Georgia", 11, QFont::Bold));
			painter.drawText(
				QRectF(plaque.left() + 4, plaque.top() + 3,
					plaque.width() - 8, 20),
				Qt::AlignCenter,
				name
			);

			painter.setPen(QColor("#f6d675"));
			painter.setFont(QFont("Georgia", 10));
			painter.drawText(
				QRectF(plaque.left() + 4, plaque.top() + 24,
					plaque.width() - 8, 18),
				Qt::AlignCenter,
				chips
			);

			//Display the player's status.
			QString statusLabel;
			QColor statusColor;

			switch (status)
			{
			case PlayerStatus::Active:
				break;

			case PlayerStatus::Folded:
				statusLabel = "FOLDED";
				statusColor = QColor("#e57373");
				break;

			case PlayerStatus::AllIn:
				break;

			case PlayerStatus::Eliminated:
				statusLabel = "ELIMINATED";
				statusColor = QColor("#9e9e9e");
				break;
			}

			if (!statusLabel.isEmpty())
			{
				painter.setPen(statusColor);
				painter.setFont(QFont("Georgia", 9, QFont::Bold));
				painter.drawText(
					QRectF(plaque.left() + 4, plaque.top() + 43,
						plaque.width() - 8, 22),
					Qt::AlignCenter,
					statusLabel
				);
			}
			else if (!handRank.isEmpty())
			{
				painter.setPen(QColor("#8ee521"));
				painter.setFont(QFont("Georgia", 9, QFont::Bold));
				painter.drawText(
					QRectF(plaque.left() + 4, plaque.top() + 43,
						plaque.width() - 8, 22),
					Qt::AlignCenter,
					handRank
				);
			}
		};

	auto drawCardBack = [&](int x, int y)
		{
			QRect card(x, y, 39, 55);

			painter.setPen(QPen(QColor("#e7c45d"), 2));
			painter.setBrush(QColor("#f2eee2"));
			painter.drawRoundedRect(card, 5, 5);

			QRect inner = card.adjusted(4, 4, -4, -4);

			painter.setPen(QPen(QColor("#a9c7e8"), 1));
			painter.setBrush(QColor("#174f91"));
			painter.drawRoundedRect(inner, 3, 3);

			painter.setPen(QPen(QColor("#8eb5e3"), 1));
			painter.drawLine(inner.topLeft(), inner.bottomRight());
			painter.drawLine(inner.topRight(), inner.bottomLeft());
		};

	auto drawCard = [&](int x, int y,
		const QString& value, const QString& suit,
		bool red)
		{
			QRect card(x, y, 55, 76);

			painter.setPen(QPen(QColor("#d9cba5"), 1));
			painter.setBrush(QColor("#fffdf4"));
			painter.drawRoundedRect(card, 5, 5);

			painter.setPen(red ? QColor("#c62828") : QColor("#172b25"));
			painter.setFont(QFont("Georgia", 14, QFont::Bold));

			painter.drawText(
				QRect(x + 5, y + 4, 25, 23),
				Qt::AlignLeft | Qt::AlignTop,
				value
			);

			painter.setFont(QFont("Georgia", 17, QFont::Bold));
			painter.drawText(
				QRect(x + 5, y + 25, 45, 35),
				Qt::AlignCenter,
				suit
			);
		};

	auto drawSmallCard = [&](int x, int y,
		const QString& value, const QString& suit,
		bool red)
		{
			QRect card(x, y, 39, 55);

			painter.setPen(QPen(QColor("#d9cba5"), 1));
			painter.setBrush(QColor("#fffdf4"));
			painter.drawRoundedRect(card, 5, 5);

			painter.setPen(red ? QColor("#c62828") : QColor("#172b25"));
			painter.setFont(QFont("Georgia", 10, QFont::Bold));

			painter.drawText(
				QRect(x + 3, y + 3, 20, 18),
				Qt::AlignLeft | Qt::AlignTop,
				value
			);

			painter.setFont(QFont("Georgia", 13, QFont::Bold));

			painter.drawText(
				QRect(x + 2, y + 19, 35, 30),
				Qt::AlignCenter,
				suit
			);
		};

	//Bot players
	const int botX[] = { 855, 735, 265, 145 };
	const int botY[] = { 365, 150, 150, 365 };
	const int botAvatarOffsets[] = { 4, 2, 1, 3 };

	const int botCardsX[][2] = {
		{ 753, 795 }, //Bot 1
		{ 685, 727 }, //Bot 2
		{ 215, 257 }, //Bot 3
		{ 205, 247 }  //Bot 4
	};

	const int botCardsY[] = {
		345, //Bot 1
		245, //Bot 2
		245, //Bot 3
		345  //Bot 4
	};

	for (int i = 1; i < static_cast<int>(m_players.size()); ++i)
	{
		const PlayerInfo& player = m_players[i];
		const int seatIndex = i - 1;

		//Find player's showdown result
		const ShowdownPlayerResult* showdownPlayer = nullptr;
		QString handRank;

		if (m_showdownResult.has_value())
		{
			for (const ShowdownPlayerResult& result : m_showdownResult->players)
			{
				if (result.playerIndex == i)
				{
					showdownPlayer = &result;
					handRank = getHandRankName(result.handResult.rank);
					break;
				}
			}
		}

		//Player
		drawPlayer(
			(avatarIndex + botAvatarOffsets[seatIndex]) % 10,
			QString::fromStdString(player.name),
			QString("%1 chips").arg(player.chips),
			handRank,
			botX[seatIndex],
			botY[seatIndex],
			false,
			i == m_currentPlayerIndex,
			player.status,
			i == m_dealerIndex,
			m_handActive && i == m_smallBlindPlayerIndex,
			m_handActive && i == m_bigBlindPlayerIndex
		);

		//Draw player's private cards
		if (showdownPlayer)
		{
			for (int cardIndex = 0; cardIndex < 2; ++cardIndex)
			{
				const Card& card = showdownPlayer->privateCards[cardIndex];

				const QString rank = getRankSymbol(card.getRank());
				const QString suit = getSuitSymbol(card.getSuit());

				const bool isRed =
					card.getSuit() == CardSuit::Hearts ||
					card.getSuit() == CardSuit::Diamonds;

				drawSmallCard(
					botCardsX[seatIndex][cardIndex],
					botCardsY[seatIndex],
					rank,
					suit,
					isRed
				);
			}
		}
		else
		{
			drawCardBack(botCardsX[seatIndex][0], botCardsY[seatIndex]);
			drawCardBack(botCardsX[seatIndex][1], botCardsY[seatIndex]);
		}
	}


	painter.setPen(QPen(QColor("#e7c45d"), 2));
	painter.setBrush(QColor("#073d26"));
	painter.drawRoundedRect(QRectF(410, 270, 180, 48), 12, 12);

	painter.setPen(QColor("#f6d675"));
	painter.setFont(QFont("Georgia", 15, QFont::Bold));
	painter.drawText(QRect(410, 275, 180, 35),
		Qt::AlignCenter, QString("POT: %1").arg(m_pot));

	// Community cards
	const int startX = 348;
	const int cardY = 355;
	const int cardSpacing = 60;

	for (size_t i = 0; i < m_communityCards.size(); ++i)
	{
		const Card& card = m_communityCards[i];

		const QString rank = getRankSymbol(card.getRank());
		const QString suit = getSuitSymbol(card.getSuit());

		const bool isRed =
			card.getSuit() == CardSuit::Hearts ||
			card.getSuit() == CardSuit::Diamonds;

		drawCard(
			startX + static_cast<int>(i) * cardSpacing,
			cardY,
			rank,
			suit,
			isRed
		);
	}


	// Decorative chips
	auto drawChips = [&](int x, int y)
		{
			const QColor chipColors[] = {
				QColor("#c62828"),
				QColor("#eeeeee"),
				QColor("#245da8")
			};

			for (int i = 0; i < 3; ++i)
			{
				painter.setPen(QPen(QColor("#f2d78a"), 2));
				painter.setBrush(chipColors[i]);
				painter.drawEllipse(x + i * 17, y, 25, 25);

				painter.setPen(QPen(QColor("#ffffff"), 1));
				painter.drawEllipse(x + i * 17 + 5, y + 5, 15, 15);
			}
		};

	drawChips(455, 450);

	// Human player
	if (!m_players.empty())
	{
		const PlayerInfo& humanPlayer = m_players[0];

		drawPlayer(
			avatarIndex,
			QString::fromStdString(humanPlayer.name),
			QString("%1 chips").arg(humanPlayer.chips),
			"",
			500, 520,
			true,
			m_currentPlayerIndex == 0,
			humanPlayer.status,
			m_dealerIndex == 0,
			m_handActive && m_smallBlindPlayerIndex == 0,
			m_handActive && m_bigBlindPlayerIndex == 0
		);
	}

	// Human cards - face up for visual preview
	const int humanCardsStartX = 430;
	const int humanCardsY = 615;
	const int humanCardSpacing = 60;

	if (m_humanCards.has_value())
	{
		for (size_t i = 0; i < m_humanCards->size(); ++i)
		{
			const Card& card = (*m_humanCards)[i];

			const QString rank = getRankSymbol(card.getRank());
			const QString suit = getSuitSymbol(card.getSuit());

			const bool isRed =
				card.getSuit() == CardSuit::Hearts ||
				card.getSuit() == CardSuit::Diamonds;

			drawCard(
				humanCardsStartX + static_cast<int>(i) * humanCardSpacing,
				humanCardsY,
				rank,
				suit,
				isRed
			);
		}
	}

	// Action status panel - right side of player's cards
	QRectF statusPanel(565, 615, 350, 76);

	painter.setPen(QPen(QColor("#c99b35"), 2));
	painter.setBrush(QColor("#073d26"));
	painter.drawRoundedRect(statusPanel, 10, 10);

	painter.setPen(QColor("#f6d675"));
	painter.setFont(QFont("Georgia", 11, QFont::Bold));

	painter.drawText(
		statusPanel.adjusted(12, 8, -12, -8),
		Qt::AlignLeft | Qt::AlignVCenter | Qt::TextWordWrap,
		statusText
	);


	// Difficulty indicator
	const QString difficultyName =
		[this]() -> QString
		{
			switch (m_difficulty)
			{
			case BotDifficulty::Easy: return "Easy";
			case BotDifficulty::Medium: return "Medium";
			case BotDifficulty::Hard: return "Hard";
			}

			return "Unknown";
		}();

	painter.setPen(QColor("#f5e6b3"));
	painter.setFont(QFont("Georgia", 10));

	painter.drawText(
		QRect(20, 735, 200, 18),
		Qt::AlignLeft | Qt::AlignVCenter,
		"Difficulty: " + difficultyName
	);
}
