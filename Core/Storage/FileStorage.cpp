#include "FileStorage.h"
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#include <QDate>
#include <QDebug>

FileStorage::FileStorage(QObject* parent)
    : QObject(parent), lastError("") {}

bool FileStorage::saveContacts(const QList<Contact>& contacts, const QString& filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        lastError = "Cannot open file for writing: " + filePath;
        return false;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);

    for (const Contact& contact : contacts) {
        out << contactToLine(contact) << "\n";
    }

    file.close();
    emit dataChanged();
    return true;
}

QList<Contact> FileStorage::loadContacts(const QString& filePath) {
    QList<Contact> contacts;
    lastError = "";

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (file.exists()) {
            lastError = "Cannot open file for reading: " + filePath;
        }
        return contacts;
    }

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);

    int lineNumber = 0;
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        lineNumber++;

        if (line.isEmpty()) continue;

        Contact contact = parseLine(line);
        if (contact.isValid()) {
            contacts.append(contact);
        } else {
            qWarning() << "Invalid contact data at line" << lineNumber << ":" << line;
        }
    }

    file.close();
    return contacts;
}

Contact FileStorage::parseLine(const QString& line) {
    QStringList parts = line.split("|");
    if (parts.size() < 8) return Contact();

    Contact contact(parts[1].trimmed(), parts[2].trimmed(),
                    parts[6].trimmed(), parts[7].trimmed());

    if (parts.size() > 3 && !parts[3].trimmed().isEmpty()) {
        contact.setMiddleName(parts[3].trimmed());
    }

    if (parts.size() > 4 && !parts[4].trimmed().isEmpty()) {
        contact.setAddress(parts[4].trimmed());
    }

    if (parts.size() > 5 && !parts[5].trimmed().isEmpty()) {
        contact.setBirthDate(QDate::fromString(parts[5].trimmed(), "yyyy-MM-dd"));
    }

    // Add additional phone numbers
    for (int i = 8; i < parts.size(); ++i) {
        QString phone = parts[i].trimmed();
        if (!phone.isEmpty()) {
            contact.addPhone(phone);
        }
    }

    return contact;
}

QString FileStorage::contactToLine(const Contact& contact) {
    QStringList parts;
    parts << contact.getId()
          << contact.getFirstName()
          << contact.getLastName()
          << contact.getMiddleName()
          << contact.getAddress()
          << contact.getBirthDate().toString("yyyy-MM-dd")
          << contact.getEmail();

    // Add all phone numbers
    for (const QString& phone : contact.getPhones()) {
        parts << phone;
    }

    return parts.join("|");
}
