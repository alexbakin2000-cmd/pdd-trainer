#include "MainWindow.h"
#include <QGraphicsDropShadowEffect>
#include <QApplication>
#include <QMessageBox>
#include <QCoreApplication>
#include <QScrollArea>
#include <QMenuBar>
#include <QFile>
#include <QPixmap>
#include <QPixmap>
#include <QFrame>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Тренажёр ПДД");
    setMinimumSize(900, 700);
    resize(1100, 750);

    // Инициализация
    QString appDir = QCoreApplication::applicationDirPath();
    dataLoader = new DataLoader();
    quizManager = new QuizManager(this);
    statsManager = new StatisticsManager(appDir + "/../Resources/statistics.json");

    // Загрузка вопросов
    if (!dataLoader->loadFromXml(appDir + "/../Resources/questions.xml")) {
        QMessageBox::critical(this, "Ошибка", dataLoader->getLastError());
    }

    sessionPath = appDir + "/../Resources/session.json";

    // Подключение сигналов
    connect(quizManager, &QuizManager::questionChanged, this, &MainWindow::onQuestionChanged);
    connect(quizManager, &QuizManager::answerChecked, this, &MainWindow::onAnswerChecked);
    connect(quizManager, &QuizManager::timerTick, this, &MainWindow::onTimerTick);
    connect(quizManager, &QuizManager::quizFinished, this, &MainWindow::onQuizFinished);

    // Стек экранов
    stack = new QStackedWidget(this);
    stack->setContentsMargins(0, 0, 0, 0);
    homeScreen = buildHomeScreen();
    ticketSelectScreen = buildTicketSelectScreen();
    quizScreen = buildQuizScreen();
    resultScreen = buildResultScreen();
    statsScreen = buildStatsScreen();

    stack->addWidget(homeScreen);
    stack->addWidget(ticketSelectScreen);
    stack->addWidget(quizScreen);
    stack->addWidget(resultScreen);
    stack->addWidget(statsScreen);

    setCentralWidget(stack);
    setContentsMargins(0, 0, 0, 0);
    setStyleSheet(getStyleSheet());
    menuBar()->setMaximumHeight(0);
    showHome();

    // Проверяем незаконченную сессию
    QFile sessionFile(sessionPath);
    if (sessionFile.exists()) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this,
            "Незаконченный тест",
            "Найдена незаконченная сессия. Продолжить с места остановки?",
            QMessageBox::Yes | QMessageBox::No
        );
        if (reply == QMessageBox::Yes) {
            if (quizManager->loadSession(sessionPath)) {
                stack->setCurrentWidget(quizScreen);
            }
        } else {
            sessionFile.remove();
        }
    }
}

QWidget* MainWindow::buildHomeScreen() {
    QString appDir = QCoreApplication::applicationDirPath();
    BackgroundWidget* w = new BackgroundWidget(appDir + "/../Resources/images/bg_main.jpg");

    QHBoxLayout* root = new QHBoxLayout(w);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ===== ЛЕВАЯ ПАНЕЛЬ-МЕНЮ =====
    QWidget* sidebar = new QWidget();
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(280);
    QVBoxLayout* side = new QVBoxLayout(sidebar);
    side->setContentsMargins(24, 36, 24, 28);
    side->setSpacing(10);

    QLabel* brand = new QLabel("ПДД");
    brand->setStyleSheet("font-size: 30px; font-weight: 800; color: #ffffff; letter-spacing: 3px;");
    QLabel* brandSub = new QLabel("ТРЕНАЖЁР");
    brandSub->setStyleSheet("font-size: 12px; font-weight: bold; color: #5b9bff; letter-spacing: 6px;");

    side->addWidget(brand);
    side->addWidget(brandSub);
    side->addSpacing(40);

    QPushButton* ticketBtn = new QPushButton("Тренировка по билетам");
    ticketBtn->setObjectName("navBtn");
    ticketBtn->setMinimumHeight(54);
    ticketBtn->setCursor(Qt::PointingHandCursor);
    connect(ticketBtn, &QPushButton::clicked, this, &MainWindow::showTicketSelect);

    QPushButton* examBtn = new QPushButton("Режим экзамена");
    examBtn->setObjectName("navBtn");
    examBtn->setMinimumHeight(54);
    examBtn->setCursor(Qt::PointingHandCursor);
    connect(examBtn, &QPushButton::clicked, this, &MainWindow::startExam);

    QPushButton* statsBtn = new QPushButton("Статистика");
    statsBtn->setObjectName("navBtn");
    statsBtn->setMinimumHeight(54);
    statsBtn->setCursor(Qt::PointingHandCursor);
    connect(statsBtn, &QPushButton::clicked, this, &MainWindow::showStatistics);

    side->addWidget(ticketBtn);
    side->addWidget(examBtn);
    side->addWidget(statsBtn);
    side->addStretch();

    QLabel* info = new QLabel(QString("База: %1 вопросов\n%2 билетов")
        .arg(dataLoader->getAllQuestions().size())
        .arg(dataLoader->getTicketCount()));
    info->setStyleSheet("font-size: 12px; color: #8b94a8;");
    side->addWidget(info);

    // ===== ПРАВАЯ ЧАСТЬ — приветствие =====
    QWidget* content = new QWidget();
    content->setStyleSheet("background: transparent;");
    QVBoxLayout* cont = new QVBoxLayout(content);
    cont->setContentsMargins(60, 0, 60, 0);
    cont->setAlignment(Qt::AlignVCenter | Qt::AlignLeft);

    root->addWidget(sidebar);
    root->addWidget(content, 1);

    return w;
}

QWidget* MainWindow::buildTicketSelectScreen() {
    QWidget* w = new QWidget();
    QVBoxLayout* mainLayout = new QVBoxLayout(w);
    mainLayout->setContentsMargins(30, 30, 30, 30);

    QHBoxLayout* topBar = new QHBoxLayout();
    QPushButton* backBtn = new QPushButton("← Назад");
    backBtn->setObjectName("ghostBtn");
    connect(backBtn, &QPushButton::clicked, this, &MainWindow::showHome);

    QLabel* title = new QLabel("Выберите билет");
    title->setStyleSheet("font-size: 22px; font-weight: bold; color: #ffffff;");

    topBar->addWidget(backBtn);
    topBar->addStretch();
    topBar->addWidget(title);
    topBar->addStretch();

    QScrollArea* scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    scroll->setStyleSheet("QScrollArea { border: none; background: transparent; }");

    QWidget* gridWidget = new QWidget();
    gridWidget->setStyleSheet("background: transparent;");
    ticketsGrid = new QGridLayout(gridWidget);
    ticketsGrid->setSpacing(12);

    int cols = 5;
    for (int i = 1; i <= dataLoader->getTicketCount(); i++) {
        QPushButton* btn = new QPushButton();
        btn->setMinimumSize(110, 80);
        btn->setObjectName("ticketBtn");

        TicketStats stats = statsManager->getTicketStats(i);
        if (stats.attempts > 0) {
            btn->setText(QString("Билет %1\n✓%2  ✗%3")
                .arg(i).arg(stats.bestCorrect).arg(stats.lastWrong));
            btn->setProperty("attempted", true);
        } else {
            btn->setText(QString("Билет %1").arg(i));
            btn->setProperty("attempted", false);
        }

        connect(btn, &QPushButton::clicked, this, [this, i]() {
            startTicket(i);
        });

        ticketsGrid->addWidget(btn, (i-1)/cols, (i-1)%cols);
    }

    scroll->setWidget(gridWidget);

    mainLayout->addLayout(topBar);
    mainLayout->addSpacing(20);
    mainLayout->addWidget(scroll);

    return w;
}

QWidget* MainWindow::buildQuizScreen() {
    QWidget* w = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(w);
    layout->setContentsMargins(28, 20, 28, 20);
    layout->setSpacing(14);
    layout->setAlignment(Qt::AlignTop);
    w->setContentsMargins(0, 0, 0, 0);

    // Верхняя панель
    QHBoxLayout* topBar = new QHBoxLayout();
    QPushButton* quizBackBtn = new QPushButton("← Выйти");
    quizBackBtn->setObjectName("ghostBtn");
    quizBackBtn->setCursor(Qt::PointingHandCursor);
    connect(quizBackBtn, &QPushButton::clicked, this, [this]() {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, "Выйти из теста",
            "Прервать текущий тест и вернуться на главную? Прогресс не сохранится.",
            QMessageBox::Yes | QMessageBox::No);
        if (reply == QMessageBox::Yes) {
            QFile(sessionPath).remove();
            showHome();
        }
    });
    categoryLabel = new QLabel("Билет 1");
    categoryLabel->setStyleSheet("font-size: 14px; color: #888;");
    timerLabel = new QLabel("");
    timerLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #ff6b6b;");
    counterLabel = new QLabel("1 / 20");
    counterLabel->setStyleSheet("font-size: 14px; color: #888;");
    scoreLabel = new QLabel("Счёт: 0");
    scoreLabel->setStyleSheet("font-size: 14px; font-weight: bold; color: #51cf66;");

    topBar->addWidget(quizBackBtn);
    topBar->addSpacing(16);
    topBar->addWidget(categoryLabel);
    topBar->addStretch();
    topBar->addWidget(timerLabel);
    topBar->addSpacing(20);
    topBar->addWidget(scoreLabel);
    topBar->addSpacing(20);
    topBar->addWidget(counterLabel);

    // Прогресс
    progressBar = new QProgressBar();
    progressBar->setMinimum(0);
    progressBar->setMaximum(20);
    progressBar->setValue(0);
    progressBar->setTextVisible(false);
    progressBar->setMaximumHeight(6);

    // Вопрос
    QWidget* questionCard = new QWidget();
    questionCard->setObjectName("card");
    questionCard->setMinimumHeight(80);
    QVBoxLayout* qLayout = new QVBoxLayout(questionCard);
    qLayout->setSpacing(12);

    questionLabel = new QLabel();
    questionLabel->setWordWrap(true);
    questionLabel->setStyleSheet("font-size: 17px; color: #ffffff; line-height: 1.6;");
    questionLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    explanationLabel = new QLabel();
    explanationLabel->setWordWrap(true);
    explanationLabel->setStyleSheet("font-size: 13px; color: #aaa; padding: 10px; background: #1a1a2e; border-radius: 8px;");
    explanationLabel->hide();

    imageLabel = new QLabel();
    imageLabel->setAlignment(Qt::AlignCenter);
    imageLabel->setMaximumHeight(200);
    imageLabel->hide();
    qLayout->addWidget(questionLabel);
    qLayout->addWidget(imageLabel);
    qLayout->addWidget(explanationLabel);

    // Кнопки ответов
    QWidget* answersWidget = new QWidget();
    QVBoxLayout* answersLayout = new QVBoxLayout(answersWidget);
    answersLayout->setSpacing(8);

    QString labels[] = {"А", "Б", "В", "Г"};
    for (int i = 0; i < 4; i++) {
        answerButtons[i] = new QPushButton();
        answerButtons[i]->setObjectName("answerBtn");
        answerButtons[i]->setMinimumHeight(52);
        answerButtons[i]->setProperty("label", labels[i]);
        connect(answerButtons[i], &QPushButton::clicked, this, [this, i]() {
            onAnswerButtonClicked(i);
        });
        answersLayout->addWidget(answerButtons[i]);
    }

    nextButton = new QPushButton("Следующий вопрос →");
    nextButton->setObjectName("primaryBtn");
    nextButton->setMinimumHeight(48);
    nextButton->hide();
    connect(nextButton, &QPushButton::clicked, this, &MainWindow::onNextClicked);

    layout->addLayout(topBar);
    layout->addWidget(progressBar);
    layout->addWidget(questionCard);
    layout->addWidget(answersWidget);
    layout->addStretch();
    layout->addWidget(nextButton);

    return w;
}

QWidget* MainWindow::buildResultScreen() {
    QWidget* w = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(w);
    layout->setAlignment(Qt::AlignCenter);

    QWidget* card = new QWidget();
    card->setObjectName("card");
    card->setMaximumWidth(480);
    QVBoxLayout* cardLayout = new QVBoxLayout(card);
    cardLayout->setSpacing(16);
    cardLayout->setContentsMargins(32, 32, 32, 32);

    resultTitleLabel = new QLabel();
    resultTitleLabel->setAlignment(Qt::AlignCenter);
    resultTitleLabel->setStyleSheet("font-size: 24px; font-weight: bold; color: #ffffff;");

    QHBoxLayout* statsRow = new QHBoxLayout();

    auto makeStat = [](QLabel*& label, QString title, QString color) {
        QWidget* stat = new QWidget();
        stat->setObjectName("statCard");
        QVBoxLayout* l = new QVBoxLayout(stat);
        label = new QLabel("0");
        label->setAlignment(Qt::AlignCenter);
        label->setStyleSheet(QString("font-size: 32px; font-weight: bold; color: %1;").arg(color));
        QLabel* t = new QLabel(title);
        t->setAlignment(Qt::AlignCenter);
        t->setStyleSheet("font-size: 12px; color: #888;");
        l->addWidget(label);
        l->addWidget(t);
        return stat;
    };

    statsRow->addWidget(makeStat(resultCorrectLabel, "Правильно", "#51cf66"));
    statsRow->addWidget(makeStat(resultWrongLabel, "Ошибок", "#ff6b6b"));
    statsRow->addWidget(makeStat(resultPercentLabel, "Результат", "#339af0"));

    resultBestLabel = new QLabel();
    resultBestLabel->setAlignment(Qt::AlignCenter);
    resultBestLabel->setStyleSheet("font-size: 13px; color: #888;");

    QPushButton* retryBtn = new QPushButton("Пройти ещё раз");
    retryBtn->setObjectName("primaryBtn");
    retryBtn->setMinimumHeight(48);
    connect(retryBtn, &QPushButton::clicked, this, [this]() {
        stack->setCurrentWidget(ticketSelectScreen);
    });

    QPushButton* homeBtn = new QPushButton("На главную");
    homeBtn->setObjectName("ghostBtn");
    homeBtn->setMinimumHeight(48);
    connect(homeBtn, &QPushButton::clicked, this, &MainWindow::showHome);

    cardLayout->addWidget(resultTitleLabel);
    cardLayout->addLayout(statsRow);
    cardLayout->addWidget(resultBestLabel);
    cardLayout->addWidget(retryBtn);
    cardLayout->addWidget(homeBtn);

    layout->addWidget(card, 0, Qt::AlignCenter);
    return w;
}

QWidget* MainWindow::buildStatsScreen() {
    QWidget* w = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(w);
    layout->setContentsMargins(30, 20, 30, 20);
    layout->setSpacing(12);

    // Верхняя панель
    QHBoxLayout* topBar = new QHBoxLayout();
    QPushButton* backBtn = new QPushButton("← Назад");
    backBtn->setObjectName("ghostBtn");
    connect(backBtn, &QPushButton::clicked, this, &MainWindow::showHome);

    QLabel* title = new QLabel("Статистика");
    title->setStyleSheet("font-size: 22px; font-weight: bold; color: #ffffff;");

    topBar->addWidget(backBtn);
    topBar->addStretch();
    topBar->addWidget(title);
    topBar->addStretch();

    layout->addLayout(topBar);
    layout->addSpacing(10);

    // Общая статистика
    QWidget* summaryCard = new QWidget();
    summaryCard->setObjectName("card");
    QHBoxLayout* summaryLayout = new QHBoxLayout(summaryCard);

    auto makeSummaryItem = [](QString value, QString label, QString color) {
        QWidget* item = new QWidget();
        QVBoxLayout* l = new QVBoxLayout(item);
        QLabel* val = new QLabel(value);
        val->setAlignment(Qt::AlignCenter);
        val->setStyleSheet(QString("font-size: 28px; font-weight: bold; color: %1;").arg(color));
        QLabel* lbl = new QLabel(label);
        lbl->setAlignment(Qt::AlignCenter);
        lbl->setStyleSheet("font-size: 12px; color: #888;");
        l->addWidget(val);
        l->addWidget(lbl);
        return item;
    };

    int totalAttempts = statsManager->getTotalAttempts();
    int avgScore = (int)statsManager->getAverageScore();

    summaryLayout->addWidget(makeSummaryItem(QString::number(totalAttempts), "Попыток", "#339af0"));
    summaryLayout->addWidget(makeSummaryItem(QString::number(avgScore) + "%", "Средний результат", "#51cf66"));

    layout->addWidget(summaryCard);

    // История попыток
    QLabel* historyTitle = new QLabel("История попыток");
    historyTitle->setStyleSheet("font-size: 16px; font-weight: bold; color: #ffffff;");
    layout->addWidget(historyTitle);

    QScrollArea* scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    scroll->setStyleSheet("QScrollArea { border: none; background: transparent; }");

    QWidget* historyWidget = new QWidget();
    historyWidget->setStyleSheet("background: transparent;");
    QVBoxLayout* historyLayout = new QVBoxLayout(historyWidget);
    historyLayout->setSpacing(8);

    QVector<AttemptResult> history = statsManager->getHistory();

    if (history.isEmpty()) {
        QLabel* empty = new QLabel("Нет истории попыток");
        empty->setAlignment(Qt::AlignCenter);
        empty->setStyleSheet("font-size: 14px; color: #666;");
        historyLayout->addWidget(empty);
    } else {
        // Показываем последние 20 попыток в обратном порядке
        int start = qMax(0, history.size() - 20);
        for (int i = history.size() - 1; i >= start; i--) {
            const AttemptResult& r = history[i];
            int pct = r.total > 0 ? (r.correct * 100 / r.total) : 0;

            QWidget* item = new QWidget();
            item->setObjectName("card");
            QHBoxLayout* itemLayout = new QHBoxLayout(item);

            QString mode = r.isExam ? "🎯 Экзамен" : QString("📋 Билет %1").arg(r.ticket);
            QLabel* modeLabel = new QLabel(mode);
            modeLabel->setStyleSheet("font-size: 14px; color: #ffffff;");

            QLabel* dateLabel = new QLabel(r.dateTime.toString("dd.MM.yyyy hh:mm"));
            dateLabel->setStyleSheet("font-size: 12px; color: #888;");

            QString pctColor = pct >= 80 ? "#51cf66" : pct >= 60 ? "#ffa94d" : "#ff6b6b";
            QLabel* resultLabel = new QLabel(QString("✓%1 ✗%2 — %3%").arg(r.correct).arg(r.wrong).arg(pct));
            resultLabel->setStyleSheet(QString("font-size: 14px; font-weight: bold; color: %1;").arg(pctColor));

            itemLayout->addWidget(modeLabel);
            itemLayout->addWidget(dateLabel);
            itemLayout->addStretch();
            itemLayout->addWidget(resultLabel);

            historyLayout->addWidget(item);
        }
    }

    historyLayout->addStretch();
    scroll->setWidget(historyWidget);
    layout->addWidget(scroll);

    return w;
}

void MainWindow::showHome() {
    stack->setCurrentWidget(homeScreen);
}

void MainWindow::showTicketSelect() {
    updateTicketButtons();
    stack->setCurrentWidget(ticketSelectScreen);
}

void MainWindow::showStatistics() {
    stack->setCurrentWidget(statsScreen);
}

void MainWindow::updateTicketButtons() {
    for (int i = 0; i < ticketsGrid->count(); i++) {
        QPushButton* btn = qobject_cast<QPushButton*>(ticketsGrid->itemAt(i)->widget());
        if (!btn) continue;
        int ticketNum = i + 1;
        TicketStats stats = statsManager->getTicketStats(ticketNum);
        if (stats.attempts > 0) {
            btn->setText(QString("Билет %1\n✓ %2  ✗ %3")
                .arg(ticketNum).arg(stats.bestCorrect).arg(stats.lastWrong));
            btn->setStyleSheet("QPushButton { background: #1a3a2a; border: 1px solid #2f9e44; border-radius: 10px; color: #51cf66; font-size: 13px; } QPushButton:hover { background: #2f9e44; color: white; }");
        }
    }
}

void MainWindow::startTicket(int ticketNumber) {
    QVector<Question> questions = dataLoader->getTicketQuestions(ticketNumber);
    quizManager->startTicket(ticketNumber, questions);
    categoryLabel->setText(QString("Билет №%1").arg(ticketNumber));
    timerLabel->setText("");
    progressBar->setMaximum(questions.size());
    stack->setCurrentWidget(quizScreen);
}

void MainWindow::startExam() {
    QVector<Question> questions = dataLoader->getRandomQuestions(20);
    quizManager->startExam(questions);
    categoryLabel->setText("Экзамен");
    progressBar->setMaximum(20);
    stack->setCurrentWidget(quizScreen);
}

void MainWindow::onQuestionChanged(int index) {
    updateQuizScreen(index);
}

void MainWindow::updateQuizScreen(int index) {
    Question q = quizManager->currentQuestion();
    int total = quizManager->totalQuestions();

    questionLabel->setText(q.text);
    counterLabel->setText(QString("%1 / %2").arg(index + 1).arg(total));
    progressBar->setValue(index);
    scoreLabel->setText(QString("✓ %1  ✗ %2")
        .arg(quizManager->correctCount())
        .arg(quizManager->wrongCount()));

    explanationLabel->hide();
    imageLabel->hide();
    nextButton->hide();
    resetAnswerButtons();

    if (q.hasImage && !q.imagePath.isEmpty()) {
        QString appDir = QCoreApplication::applicationDirPath();
        QString imgPath = appDir + "/../Resources/" + q.imagePath;
        QPixmap pix(imgPath);
        if (!pix.isNull()) {
            imageLabel->setPixmap(pix.scaledToHeight(180, Qt::SmoothTransformation));
            imageLabel->show();
        }
    }

    if (q.hasImage && !q.imagePath.isEmpty()) {
        QString appDir = QCoreApplication::applicationDirPath();
        QString imgPath = appDir + "/../Resources/" + q.imagePath;
        QPixmap pix(imgPath);
        if (!pix.isNull()) {
            imageLabel->setPixmap(pix.scaledToHeight(180, Qt::SmoothTransformation));
            imageLabel->show();
        }
    }

    for (int i = 0; i < 4; i++) {
        if (i < q.options.size()) {
            answerButtons[i]->setText(QString("%1.  %2")
                .arg(QString("АБВГ").at(i))
                .arg(q.options[i]));
            answerButtons[i]->show();
            answerButtons[i]->setEnabled(true);
        } else {
            answerButtons[i]->hide();
        }
    }
}

void MainWindow::onAnswerButtonClicked(int index) {
    quizManager->answerQuestion(index);
}

void MainWindow::onAnswerChecked(bool correct, int correctIndex) {
    scoreLabel->setText(QString("✓ %1  ✗ %2").arg(quizManager->correctCount()).arg(quizManager->wrongCount()));
    quizManager->saveSession(sessionPath);
    Question q = quizManager->currentQuestion();

    for (int i = 0; i < 4; i++) {
        answerButtons[i]->setEnabled(false);
        if (i == correctIndex) {
            answerButtons[i]->setStyleSheet(
                "QPushButton { background: #1a3a2a; border: 2px solid #2f9e44; "
                "border-radius: 10px; color: #51cf66; font-size: 14px; padding: 12px; text-align: left; }");
        }
    }

    if (!correct) {
        // Найти нажатую кнопку (не правильную)
        for (int i = 0; i < 4; i++) {
            if (i != correctIndex && !answerButtons[i]->isEnabled()) {
                answerButtons[i]->setStyleSheet(
                    "QPushButton { background: #3a1a1a; border: 2px solid #c92a2a; "
                    "border-radius: 10px; color: #ff6b6b; font-size: 14px; padding: 12px; text-align: left; }");
                break;
            }
        }
    }

    if (quizManager->mode() == QuizMode::Ticket) {
        explanationLabel->setText("💡 " + q.explanation);
        explanationLabel->show();
    }

    nextButton->show();
}

void MainWindow::onTimerTick(int secondsLeft) {
    timerLabel->setText("⏱ " + formatTime(secondsLeft));
    if (secondsLeft <= 60) {
        timerLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #ff6b6b;");
    }
}

void MainWindow::onNextClicked() {
    quizManager->nextQuestion();
}

void MainWindow::onQuizFinished(AttemptResult result) {
    QFile(sessionPath).remove();
    statsManager->saveResult(result);

    int pct = result.total > 0 ? (result.correct * 100 / result.total) : 0;

    QString title, emoji;
    if (pct >= 90) { title = "Отлично!"; emoji = "🏆"; }
    else if (pct >= 70) { title = "Хороший результат"; emoji = "👍"; }
    else { title = "Нужно потренироваться"; emoji = "📚"; }

    resultTitleLabel->setText(emoji + "  " + title);
    resultCorrectLabel->setText(QString::number(result.correct));
    resultWrongLabel->setText(QString::number(result.wrong));
    resultPercentLabel->setText(QString::number(pct) + "%");

    if (!result.isExam) {
        TicketStats stats = statsManager->getTicketStats(result.ticket);
        resultBestLabel->setText(QString("Лучший результат по этому билету: %1 из %2")
            .arg(stats.bestCorrect).arg(result.total));
    } else {
        resultBestLabel->setText(QString("Среднее по всем попыткам: %1%")
            .arg((int)statsManager->getAverageScore()));
    }

    updateTicketButtons();
    stack->setCurrentWidget(resultScreen);
}

void MainWindow::resetAnswerButtons() {
    QString style =
        "QPushButton { background: #2a2a3e; border: 1px solid #444; "
        "border-radius: 10px; color: #ffffff; font-size: 14px; "
        "padding: 12px; text-align: left; }"
        "QPushButton:hover { background: #3a3a5e; border-color: #339af0; }"
        "QPushButton:disabled { opacity: 0.7; }";
    for (int i = 0; i < 4; i++) {
        answerButtons[i]->setStyleSheet(style);
    }
}

QString MainWindow::formatTime(int seconds) {
    int m = seconds / 60;
    int s = seconds % 60;
    return QString("%1:%2").arg(m).arg(s, 2, 10, QChar('0'));
}

QString MainWindow::getStyleSheet() {
    return R"(
        QMainWindow, QWidget {
            background-color: #12121f;
            color: #ffffff;
            font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', sans-serif;
        }
        QWidget#card {
            background: rgba(15, 17, 28, 0.72);
            border: 1px solid rgba(255, 255, 255, 0.10);
            border-radius: 20px;
            padding: 24px;
        }
        QWidget#statCard {
            background: #1e1e30;
            border: 1px solid #2a2a40;
            border-radius: 12px;
            padding: 12px;
        }
        QPushButton#primaryBtn {
            background: #2f6fed;
            color: white;
            border: none;
            border-radius: 14px;
            font-size: 15px;
            font-weight: bold;
            padding: 15px;
        }
        QPushButton#primaryBtn:hover { background: #4282ff; }
        QPushButton#primaryBtn:pressed { background: #2257c4; }
        QPushButton#secondaryBtn {
            background: rgba(255, 255, 255, 0.05);
            color: #e8edf7;
            border: 1px solid rgba(255, 255, 255, 0.18);
            border-radius: 14px;
            font-size: 15px;
            font-weight: bold;
            padding: 15px;
        }
        QPushButton#secondaryBtn:hover { background: rgba(255,255,255,0.12); border-color: rgba(255,255,255,0.35); }
        QPushButton#ghostBtn {
            background: transparent;
            color: #aeb8cc;
            border: 1px solid rgba(255, 255, 255, 0.10);
            border-radius: 14px;
            font-size: 14px;
            padding: 12px;
        }
        QPushButton#ghostBtn:hover { color: #fff; background: rgba(255,255,255,0.07); }
        QPushButton#ticketBtn {
            background: #1e1e30;
            border: 1px solid #2a2a40;
            border-radius: 10px;
            color: #ffffff;
            font-size: 13px;
        }
        QPushButton#ticketBtn:hover { background: #2a2a50; border-color: #3b82f6; }
        QPushButton#answerBtn {
            background: #2a2a3e;
            border: 1px solid #444;
            border-radius: 10px;
            color: #ffffff;
            font-size: 14px;
            padding: 12px;
            text-align: left;
        }
        QPushButton#answerBtn:hover { background: #3a3a5e; border-color: #339af0; }
        QProgressBar {
            background: #2a2a3e;
            border-radius: 3px;
            border: none;
        }
        QProgressBar::chunk {
            background: #3b82f6;
            border-radius: 3px;
        }
        QScrollBar:vertical {
            background: #1e1e30;
            width: 8px;
            border-radius: 4px;
        }
        QScrollBar::handle:vertical {
            background: #444;
            border-radius: 4px;
        }
        QWidget#sidebar {
            background: rgba(10, 12, 20, 0.82);
            border-right: 1px solid rgba(255, 255, 255, 0.08);
        }
        QPushButton#navBtn {
            background: rgba(255, 255, 255, 0.04);
            color: #d8e0f0;
            border: 1px solid rgba(255, 255, 255, 0.08);
            border-radius: 12px;
            font-size: 15px;
            font-weight: 500;
            text-align: left;
            padding: 0 18px;
        }
        QPushButton#navBtn:hover {
            background: rgba(47, 111, 237, 0.85);
            color: #ffffff;
            border-color: rgba(47, 111, 237, 1.0);
        }
        QPushButton#navBtn:pressed { background: #2257c4; }
    )";
}
void MainWindow::showExam() {
    startExam();
}
