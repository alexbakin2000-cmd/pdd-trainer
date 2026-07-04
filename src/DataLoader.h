#pragma once
#include <QString>
#include <QVector>
#include <QMap>

struct Question {
    int id;
    int ticket;
    QString text;
    QVector<QString> options;
    int correctAnswer;
    QString explanation;
    bool hasImage;
    QString imagePath;
};

class DataLoader {
public:
    DataLoader();
    bool loadFromXml(const QString& filePath);
    QVector<Question> getAllQuestions() const;
    QVector<Question> getTicketQuestions(int ticketNumber) const;
    QVector<Question> getRandomQuestions(int count) const;
    QMap<int, QVector<Question>> getQuestionsByTicket() const;
    int getTicketCount() const;
    QString getLastError() const;

private:
    QVector<Question> questions;
    QMap<int, QVector<Question>> questionsByTicket;
    QString lastError;
};