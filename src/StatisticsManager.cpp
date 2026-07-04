#include "StatisticsManager.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>

StatisticsManager::StatisticsManager(const QString& filePath) : filePath(filePath) {
    loadFromFile();
}

void StatisticsManager::saveResult(const AttemptResult& result) {
    history.append(result);

    if (!result.isExam) {
        TicketStats& stats = ticketStats[result.ticket];
        stats.ticketNumber = result.ticket;
        stats.attempts++;
        stats.lastWrong = result.wrong;
        stats.lastAttempt = result.dateTime;
        if (result.correct > stats.bestCorrect) {
            stats.bestCorrect = result.correct;
        }
    }

    saveToFile();
}

TicketStats StatisticsManager::getTicketStats(int ticketNumber) const {
    return ticketStats.value(ticketNumber, {ticketNumber, 0, 0, 0, QDateTime()});
}

QVector<AttemptResult> StatisticsManager::getHistory() const {
    return history;
}

int StatisticsManager::getTotalAttempts() const {
    return history.size();
}

double StatisticsManager::getAverageScore() const {
    if (history.isEmpty()) return 0.0;
    double total = 0;
    for (const auto& r : history) {
        total += (double)r.correct / r.total * 100.0;
    }
    return total / history.size();
}

void StatisticsManager::clear() {
    history.clear();
    ticketStats.clear();
    saveToFile();
}

void StatisticsManager::loadFromFile() {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) return;

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    if (!doc.isObject()) return;
    QJsonObject root = doc.object();

    QJsonArray historyArr = root["history"].toArray();
    for (const auto& item : historyArr) {
        QJsonObject obj = item.toObject();
        AttemptResult r;
        r.ticket = obj["ticket"].toInt();
        r.correct = obj["correct"].toInt();
        r.wrong = obj["wrong"].toInt();
        r.total = obj["total"].toInt();
        r.isExam = obj["isExam"].toBool();
        r.dateTime = QDateTime::fromString(obj["dateTime"].toString(), Qt::ISODate);
        history.append(r);
    }

    QJsonObject statsObj = root["ticketStats"].toObject();
    for (const QString& key : statsObj.keys()) {
        QJsonObject s = statsObj[key].toObject();
        TicketStats ts;
        ts.ticketNumber = key.toInt();
        ts.attempts = s["attempts"].toInt();
        ts.bestCorrect = s["bestCorrect"].toInt();
        ts.lastWrong = s["lastWrong"].toInt();
        ts.lastAttempt = QDateTime::fromString(s["lastAttempt"].toString(), Qt::ISODate);
        ticketStats[ts.ticketNumber] = ts;
    }
}

void StatisticsManager::saveToFile() {
    QJsonArray historyArr;
    for (const auto& r : history) {
        QJsonObject obj;
        obj["ticket"] = r.ticket;
        obj["correct"] = r.correct;
        obj["wrong"] = r.wrong;
        obj["total"] = r.total;
        obj["isExam"] = r.isExam;
        obj["dateTime"] = r.dateTime.toString(Qt::ISODate);
        historyArr.append(obj);
    }

    QJsonObject statsObj;
    for (const auto& ts : ticketStats) {
        QJsonObject s;
        s["attempts"] = ts.attempts;
        s["bestCorrect"] = ts.bestCorrect;
        s["lastWrong"] = ts.lastWrong;
        s["lastAttempt"] = ts.lastAttempt.toString(Qt::ISODate);
        statsObj[QString::number(ts.ticketNumber)] = s;
    }

    QJsonObject root;
    root["history"] = historyArr;
    root["ticketStats"] = statsObj;

    QFile file(filePath);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(root).toJson());
        file.close();
    }
}