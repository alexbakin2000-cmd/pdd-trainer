#include "QuizManager.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

QuizManager::QuizManager(QObject* parent) : QObject(parent) {
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &QuizManager::onTimerTick);
}

void QuizManager::startTicket(int ticketNum, const QVector<Question>& qs) {
    questions = qs;
    currentIdx = 0;
    correct = 0;
    wrong = 0;
    answered = false;
    ticketNumber = ticketNum;
    quizMode = QuizMode::Ticket;
    quizState = QuizState::Running;
    emit questionChanged(currentIdx);
}

void QuizManager::startExam(const QVector<Question>& qs) {
    questions = qs;
    currentIdx = 0;
    correct = 0;
    wrong = 0;
    answered = false;
    ticketNumber = 0;
    quizMode = QuizMode::Exam;
    quizState = QuizState::Running;
    examSeconds = 1200;
    timer->start(1000);
    emit questionChanged(currentIdx);
}

void QuizManager::answerQuestion(int answerIndex) {
    if (answered || quizState != QuizState::Running) return;
    if (currentIdx >= questions.size()) return;

    answered = true;
    lastCorrect = questions[currentIdx].correctAnswer;

    if (answerIndex == lastCorrect) {
        correct++;
        emit answerChecked(true, lastCorrect);
    } else {
        wrong++;
        emit answerChecked(false, lastCorrect);
    }
}

void QuizManager::nextQuestion() {
    if (!answered) return;

    currentIdx++;
    answered = false;

    if (currentIdx >= questions.size()) {
        finishQuiz();
        return;
    }

    emit questionChanged(currentIdx);
}

void QuizManager::pauseQuiz() {
    if (quizState == QuizState::Running) {
        quizState = QuizState::Paused;
        timer->stop();
    }
}

void QuizManager::resumeQuiz() {
    if (quizState == QuizState::Paused) {
        quizState = QuizState::Running;
        if (quizMode == QuizMode::Exam) {
            timer->start(1000);
        }
    }
}

void QuizManager::finishQuiz() {
    timer->stop();
    quizState = QuizState::Finished;
    emit quizFinished(getResult());
}

Question QuizManager::currentQuestion() const {
    if (currentIdx < questions.size())
        return questions[currentIdx];
    return Question();
}

int QuizManager::currentIndex() const { return currentIdx; }
int QuizManager::totalQuestions() const { return questions.size(); }
int QuizManager::correctCount() const { return correct; }
int QuizManager::wrongCount() const { return wrong; }
int QuizManager::timeLeft() const { return examSeconds; }
QuizMode QuizManager::mode() const { return quizMode; }
QuizState QuizManager::state() const { return quizState; }
bool QuizManager::isAnswered() const { return answered; }
int QuizManager::lastCorrectAnswer() const { return lastCorrect; }

AttemptResult QuizManager::getResult() const {
    AttemptResult r;
    r.ticket = ticketNumber;
    r.correct = correct;
    r.wrong = wrong;
    r.total = questions.size();
    r.isExam = (quizMode == QuizMode::Exam);
    r.dateTime = QDateTime::currentDateTime();
    return r;
}

void QuizManager::onTimerTick() {
    examSeconds--;
    emit timerTick(examSeconds);
    if (examSeconds <= 0) {
        finishQuiz();
    }
}

bool QuizManager::saveSession(const QString& filePath) const {
    QJsonObject root;
    root["currentIdx"] = currentIdx;
    root["correct"] = correct;
    root["wrong"] = wrong;
    root["ticketNumber"] = ticketNumber;
    root["examSeconds"] = examSeconds;
    root["isExam"] = (quizMode == QuizMode::Exam);

    QJsonArray qs;
    for (const auto& q : questions) {
        QJsonObject qobj;
        qobj["id"] = q.id;
        qobj["ticket"] = q.ticket;
        qobj["text"] = q.text;
        qobj["correctAnswer"] = q.correctAnswer;
        qobj["explanation"] = q.explanation;
        qobj["hasImage"] = q.hasImage;
        qobj["imagePath"] = q.imagePath;
        QJsonArray opts;
        for (const auto& o : q.options) opts.append(o);
        qobj["options"] = opts;
        qs.append(qobj);
    }
    root["questions"] = qs;

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) return false;
    file.write(QJsonDocument(root).toJson());
    file.close();
    return true;
}

bool QuizManager::loadSession(const QString& filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) return false;

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    if (!doc.isObject()) return false;
    QJsonObject root = doc.object();

    currentIdx = root["currentIdx"].toInt();
    correct = root["correct"].toInt();
    wrong = root["wrong"].toInt();
    ticketNumber = root["ticketNumber"].toInt();
    examSeconds = root["examSeconds"].toInt();
    quizMode = root["isExam"].toBool() ? QuizMode::Exam : QuizMode::Ticket;
    quizState = QuizState::Running;
    answered = false;

    questions.clear();
    QJsonArray qs = root["questions"].toArray();
    for (const auto& item : qs) {
        QJsonObject qobj = item.toObject();
        Question q;
        q.id = qobj["id"].toInt();
        q.ticket = qobj["ticket"].toInt();
        q.text = qobj["text"].toString();
        q.correctAnswer = qobj["correctAnswer"].toInt();
        q.explanation = qobj["explanation"].toString();
        q.hasImage = qobj["hasImage"].toBool();
        q.imagePath = qobj["imagePath"].toString();
        QJsonArray opts = qobj["options"].toArray();
        for (const auto& o : opts) q.options.append(o.toString());
        questions.append(q);
    }

    if (quizMode == QuizMode::Exam) timer->start(1000);
    emit questionChanged(currentIdx);
    return true;
}