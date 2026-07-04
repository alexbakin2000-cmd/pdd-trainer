#pragma once
#include <QObject>
#include <QVector>
#include <QTimer>
#include "DataLoader.h"
#include "StatisticsManager.h"

enum class QuizMode {
    Ticket,
    Exam
};

enum class QuizState {
    Idle,
    Running,
    Paused,
    Finished
};

class QuizManager : public QObject {
    Q_OBJECT

public:
    explicit QuizManager(QObject* parent = nullptr);

    void startTicket(int ticketNumber, const QVector<Question>& questions);
    void startExam(const QVector<Question>& questions);
    void answerQuestion(int answerIndex);
    void nextQuestion();
    void pauseQuiz();
    void resumeQuiz();
    void finishQuiz();

    Question currentQuestion() const;
    int currentIndex() const;
    int totalQuestions() const;
    int correctCount() const;
    int wrongCount() const;
    int timeLeft() const;
    QuizMode mode() const;
    QuizState state() const;
    bool isAnswered() const;
    int lastCorrectAnswer() const;

    AttemptResult getResult() const;
    bool saveSession(const QString& filePath) const;
    bool loadSession(const QString& filePath);

signals:
    void questionChanged(int index);
    void answerChecked(bool correct, int correctIndex);
    void timerTick(int secondsLeft);
    void quizFinished(AttemptResult result);
    void errorOccurred(QString message);

private slots:
    void onTimerTick();

private:
    QVector<Question> questions;
    int currentIdx = 0;
    int correct = 0;
    int wrong = 0;
    bool answered = false;
    int lastCorrect = 0;
    QuizMode quizMode = QuizMode::Ticket;
    QuizState quizState = QuizState::Idle;
    int ticketNumber = 0;
    int examSeconds = 1200;

    QTimer* timer;

    void setupTimer();
};