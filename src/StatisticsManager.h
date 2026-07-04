#pragma once
#include <QString>
#include <QMap>
#include <QVector>
#include <QDateTime>

struct AttemptResult {
    int ticket;        // 0 = экзамен
    int correct;
    int wrong;
    int total;
    QDateTime dateTime;
    bool isExam;
};

struct TicketStats {
    int ticketNumber;
    int attempts;
    int bestCorrect;
    int lastWrong;
    QDateTime lastAttempt;
};

class StatisticsManager {
public:
    StatisticsManager(const QString& filePath);
    void saveResult(const AttemptResult& result);
    TicketStats getTicketStats(int ticketNumber) const;
    QVector<AttemptResult> getHistory() const;
    int getTotalAttempts() const;
    double getAverageScore() const;
    void clear();

private:
    QString filePath;
    QVector<AttemptResult> history;
    QMap<int, TicketStats> ticketStats;

    void loadFromFile();
    void saveToFile();
};