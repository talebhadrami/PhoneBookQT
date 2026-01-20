#pragma once

#include <QObject>
#include <QList>
#include  "../Contact.h"

class FileStorage : public QObject {
    Q_OBJECT

public:
    explicit FileStorage(QObject* parent = nullptr);

    bool saveContacts(const QList<Contact>& contacts, const QString& filePath = "contacts.txt");
    QList<Contact> loadContacts(const QString& filePath = "contacts.txt");

    QString getLastError() const { return lastError; }

signals:
    void dataChanged();

private:
    QString lastError;

    Contact parseLine(const QString& line);
    QString contactToLine(const Contact& contact);
};
