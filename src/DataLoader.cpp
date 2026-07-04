#include "DataLoader.h"
#include <QFile>
#include <QXmlStreamReader>
#include <QRandomGenerator>
#include <algorithm>

DataLoader::DataLoader() {}

bool DataLoader::loadFromXml(const QString& filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        lastError = "Не удалось открыть файл: " + filePath;
        return false;
    }

    QXmlStreamReader xml(&file);
    Question current;
    bool inOptions = false;

    while (!xml.atEnd() && !xml.hasError()) {
        QXmlStreamReader::TokenType token = xml.readNext();

        if (token == QXmlStreamReader::StartElement) {
            QString name = xml.name().toString();

            if (name == "question") {
                current = Question();
                current.id = xml.attributes().value("id").toInt();
                current.ticket = xml.attributes().value("ticket").toInt();
                current.hasImage = xml.attributes().value("hasImage").toString() == "true";
            }
            else if (name == "text") {
                current.text = xml.readElementText();
            }
            else if (name == "options") {
                inOptions = true;
            }
            else if (name == "option" && inOptions) {
                current.options.append(xml.readElementText());
            }
            else if (name == "correctAnswer") {
                current.correctAnswer = xml.readElementText().toInt();
            }
            else if (name == "explanation") {
                current.explanation = xml.readElementText();
            }
            else if (name == "image") {
                current.imagePath = xml.readElementText();
            }
        }
        else if (token == QXmlStreamReader::EndElement) {
            QString name = xml.name().toString();
            if (name == "options") {
                inOptions = false;
            }
            else if (name == "question") {
                questions.append(current);
                questionsByTicket[current.ticket].append(current);
            }
        }
    }

    if (xml.hasError()) {
        lastError = "Ошибка парсинга XML: " + xml.errorString();
        file.close();
        return false;
    }

    file.close();
    return true;
}

QVector<Question> DataLoader::getAllQuestions() const {
    return questions;
}

QVector<Question> DataLoader::getTicketQuestions(int ticketNumber) const {
    return questionsByTicket.value(ticketNumber);
}

QVector<Question> DataLoader::getRandomQuestions(int count) const {
    QVector<Question> all = questions;
    for (int i = all.size() - 1; i > 0; i--) {
        int j = QRandomGenerator::global()->bounded(i + 1);
        std::swap(all[i], all[j]);
    }
    return all.mid(0, qMin(count, all.size()));
}

QMap<int, QVector<Question>> DataLoader::getQuestionsByTicket() const {
    return questionsByTicket;
}

int DataLoader::getTicketCount() const {
    return questionsByTicket.size();
}

QString DataLoader::getLastError() const {
    return lastError;
}