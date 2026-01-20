#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QList>
#include "../Contact.h"

class DatabaseStorage : public QObject {
    Q_OBJECT

public:
    explicit DatabaseStorage(QObject* parent = nullptr);
    ~DatabaseStorage();

    // Database connection - POSTGRESQL
    bool connect(const QString& host = "localhost",
                 int port = 5433,
                 const QString& databaseName = "phonebook",
                 const QString& userName = "postgres",
                 const QString& password = "password");

    bool isConnected() const { return db.isOpen(); }
    QString getLastError() const { return lastError; }
    void disconnect();

    // CRUD Operations
    bool addContact(const Contact& contact);
    bool updateContact(const Contact& contact);
    bool deleteContact(const QString& id);
    QList<Contact> loadAllContacts();
    Contact findContactById(const QString& id);
    QList<Contact> searchContacts(const QString& term);

    // Synchronization with FileStorage
    bool syncFromList(const QList<Contact>& contacts);

signals:
    void connectionStatusChanged(bool connected);
    void dataChanged();

private:
    QSqlDatabase db;
    QString lastError;

    bool createTablesIfNeeded();
    bool addPhoneNumbers(const QString& contactId, const QList<QString>& phones);
    QList<QString> getPhoneNumbers(const QString& contactId);
    bool clearPhoneNumbers(const QString& contactId);
    Contact contactFromQuery(const QSqlQuery& query);
};
