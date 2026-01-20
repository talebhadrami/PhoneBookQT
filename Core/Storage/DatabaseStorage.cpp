#include "DatabaseStorage.h"
#include <QDebug>
#include <QUuid>
#include <QCoreApplication>
#include <QSqlDatabase>
#include <QDateTime>

DatabaseStorage::DatabaseStorage(QObject* parent)
    : QObject(parent), lastError("") {
    qDebug() << "DatabaseStorage created";
}

DatabaseStorage::~DatabaseStorage() {
    disconnect();
}

bool DatabaseStorage::connect(const QString& host, int port,
                              const QString& databaseName,
                              const QString& userName,
                              const QString& password) {

    qDebug() << "=== PostgreSQL Connection ===";
    qDebug() << "Available SQL drivers:" << QSqlDatabase::drivers();

    // Check if PostgreSQL driver is available
    if (!QSqlDatabase::isDriverAvailable("QPSQL")) {
        lastError = "PostgreSQL driver (QPSQL) not available!\n"
                    "Available drivers: " + QSqlDatabase::drivers().join(", ");
        qDebug() << lastError;
        return false;
    }

    // Close any existing connection
    if (db.isOpen()) {
        db.close();
    }

    // USE POSTGRESQL AS REQUIRED IN THE SUBJECT
    QString connName = QString("phonebook_pg_%1").arg(QDateTime::currentMSecsSinceEpoch());
    db = QSqlDatabase::addDatabase("QPSQL", connName);  // QPSQL for PostgreSQL

    // Configure PostgreSQL connection
    db.setHostName(host);
    db.setPort(port);
    db.setDatabaseName(databaseName);
    db.setUserName(userName);
    db.setPassword(password);

    // Additional connection options
    db.setConnectOptions("connect_timeout=5");

    qDebug() << "Connecting to PostgreSQL...";
    qDebug() << "Host:" << host << "Port:" << port;
    qDebug() << "Database:" << databaseName << "User:" << userName;

    if (!db.open()) {
        lastError = db.lastError().text();
        qDebug() << "PostgreSQL connection failed:" << lastError;
        return false;
    }

    qDebug() << "Connected to PostgreSQL successfully!";

    // Create PostgreSQL tables
    if (!createTablesIfNeeded()) {
        disconnect();
        return false;
    }

    emit connectionStatusChanged(true);
    return true;
}

void DatabaseStorage::disconnect() {
    if (db.isOpen()) {
        QString connectionName = db.connectionName();
        db.close();
        QSqlDatabase::removeDatabase(connectionName);
        emit connectionStatusChanged(false);
    }
}

bool DatabaseStorage::createTablesIfNeeded() {
    QSqlQuery query(db);

    // Table contacts - PostgreSQL syntax
    QString createContacts = R"(
        CREATE TABLE IF NOT EXISTS contacts (
            id VARCHAR(36) PRIMARY KEY,
            first_name VARCHAR(100) NOT NULL,
            last_name VARCHAR(100) NOT NULL,
            middle_name VARCHAR(100),
            address TEXT,
            birth_date DATE,
            email VARCHAR(255) NOT NULL,
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        )
    )";

    if (!query.exec(createContacts)) {
        lastError = query.lastError().text();
        qDebug() << "Error creating contacts table:" << lastError;
        return false;
    }

    // Table phone_numbers - PostgreSQL syntax
    QString createPhones = R"(
        CREATE TABLE IF NOT EXISTS phone_numbers (
            id SERIAL PRIMARY KEY,
            contact_id VARCHAR(36) REFERENCES contacts(id) ON DELETE CASCADE,
            phone_number VARCHAR(20) NOT NULL,
            phone_type VARCHAR(20) DEFAULT 'other'
        )
    )";

    if (!query.exec(createPhones)) {
        lastError = query.lastError().text();
        qDebug() << "Error creating phone_numbers table:" << lastError;
        return false;
    }

    // Create an index to improve search performance
    QString createIndex = R"(
        CREATE INDEX IF NOT EXISTS idx_contacts_names
        ON contacts(last_name, first_name)
    )";

    query.exec(createIndex); // Ignore errors (index may already exist)

    qDebug() << "PostgreSQL tables created/verified successfully";
    return true;
}

bool DatabaseStorage::addContact(const Contact& contact) {
    if (!db.isOpen()) {
        lastError = "Not connected to database";
        return false;
    }

    QSqlQuery query(db);
    db.transaction();

    // Insert the contact
    query.prepare(
        "INSERT INTO contacts (id, first_name, last_name, middle_name, "
        "address, birth_date, email) "
        "VALUES (:id, :first_name, :last_name, :middle_name, "
        ":address, :birth_date, :email)"
        );

    query.bindValue(":id", contact.getId());
    query.bindValue(":first_name", contact.getFirstName());
    query.bindValue(":last_name", contact.getLastName());
    query.bindValue(":middle_name", contact.getMiddleName());
    query.bindValue(":address", contact.getAddress());
    query.bindValue(":birth_date", contact.getBirthDate());
    query.bindValue(":email", contact.getEmail());

    if (!query.exec()) {
        lastError = query.lastError().text();
        db.rollback();
        qDebug() << "Error adding contact:" << lastError;
        return false;
    }

    // Add phone numbers
    if (!addPhoneNumbers(contact.getId(), contact.getPhones())) {
        db.rollback();
        return false;
    }

    db.commit();
    emit dataChanged();
    return true;
}

bool DatabaseStorage::addPhoneNumbers(const QString& contactId, const QList<QString>& phones) {
    if (phones.isEmpty()) return true;

    QSqlQuery query(db);
    query.prepare(
        "INSERT INTO phone_numbers (contact_id, phone_number) "
        "VALUES (:contact_id, :phone_number)"
        );

    for (const QString& phone : phones) {
        query.bindValue(":contact_id", contactId);
        query.bindValue(":phone_number", phone);

        if (!query.exec()) {
            lastError = query.lastError().text();
            qDebug() << "Error adding phone:" << lastError;
            return false;
        }
    }

    return true;
}

QList<Contact> DatabaseStorage::loadAllContacts() {
    QList<Contact> contacts;

    if (!db.isOpen()) {
        lastError = "Not connected to database";
        return contacts;
    }

    QSqlQuery query(db);

    // PostgreSQL query with string_agg (simpler alternative to array_agg)
    // Note: string_agg is available in PostgreSQL 9.0+
    QString sql =
        "SELECT c.*, "
        "COALESCE(string_agg(pn.phone_number, ',' ORDER BY pn.id), '') as phones "
        "FROM contacts c "
        "LEFT JOIN phone_numbers pn ON c.id = pn.contact_id "
        "GROUP BY c.id "
        "ORDER BY c.last_name, c.first_name";

    qDebug() << "Executing query:" << sql;

    if (!query.exec(sql)) {
        lastError = query.lastError().text();
        qDebug() << "Error loading contacts:" << lastError;
        return contacts;
    }

    while (query.next()) {
        contacts.append(contactFromQuery(query));
    }

    qDebug() << "Loaded" << contacts.size() << "contacts from PostgreSQL database";
    return contacts;
}

Contact DatabaseStorage::contactFromQuery(const QSqlQuery& query) {
    Contact contact(
        query.value("first_name").toString(),
        query.value("last_name").toString(),
        query.value("email").toString(),
        ""  // First phone will be added after
        );

    // Retrieve the original ID
    QString id = query.value("id").toString();

    // Note: The ID is not stored in the Contact class currently
    // You might want to add a setId() method to your Contact class

    // Set other properties
    contact.setMiddleName(query.value("middle_name").toString());
    contact.setAddress(query.value("address").toString());
    contact.setBirthDate(query.value("birth_date").toDate());

    // Retrieve phones from string_agg
    QString phonesStr = query.value("phones").toString();
    if (!phonesStr.isEmpty()) {
        QStringList phones = phonesStr.split(",", Qt::SkipEmptyParts);

        for (const QString& phone : phones) {
            QString trimmedPhone = phone.trimmed();
            if (!trimmedPhone.isEmpty()) {
                contact.addPhone(trimmedPhone);
            }
        }
    }

    return contact;
}

bool DatabaseStorage::updateContact(const Contact& contact) {
    if (!db.isOpen()) {
        lastError = "Not connected to database";
        return false;
    }

    QSqlQuery query(db);
    db.transaction();

    // Update the contact
    query.prepare(
        "UPDATE contacts SET "
        "first_name = :first_name, "
        "last_name = :last_name, "
        "middle_name = :middle_name, "
        "address = :address, "
        "birth_date = :birth_date, "
        "email = :email "
        "WHERE id = :id"
        );

    query.bindValue(":id", contact.getId());
    query.bindValue(":first_name", contact.getFirstName());
    query.bindValue(":last_name", contact.getLastName());
    query.bindValue(":middle_name", contact.getMiddleName());
    query.bindValue(":address", contact.getAddress());
    query.bindValue(":birth_date", contact.getBirthDate());
    query.bindValue(":email", contact.getEmail());

    if (!query.exec()) {
        lastError = query.lastError().text();
        db.rollback();
        qDebug() << "Error updating contact:" << lastError;
        return false;
    }

    // Delete old phone numbers
    if (!clearPhoneNumbers(contact.getId())) {
        db.rollback();
        return false;
    }

    // Add new phone numbers
    if (!addPhoneNumbers(contact.getId(), contact.getPhones())) {
        db.rollback();
        return false;
    }

    db.commit();
    emit dataChanged();
    return true;
}

bool DatabaseStorage::clearPhoneNumbers(const QString& contactId) {
    QSqlQuery query(db);
    query.prepare("DELETE FROM phone_numbers WHERE contact_id = :contact_id");
    query.bindValue(":contact_id", contactId);

    if (!query.exec()) {
        lastError = query.lastError().text();
        qDebug() << "Error clearing phone numbers:" << lastError;
        return false;
    }

    return true;
}

bool DatabaseStorage::deleteContact(const QString& id) {
    if (!db.isOpen()) {
        lastError = "Not connected to database";
        return false;
    }

    QSqlQuery query(db);
    query.prepare("DELETE FROM contacts WHERE id = :id");
    query.bindValue(":id", id);

    if (!query.exec()) {
        lastError = query.lastError().text();
        qDebug() << "Error deleting contact:" << lastError;
        return false;
    }

    emit dataChanged();
    return true;
}

Contact DatabaseStorage::findContactById(const QString& id) {
    Contact contact;

    if (!db.isOpen()) {
        lastError = "Not connected to database";
        return contact;
    }

    QSqlQuery query(db);
    query.prepare(
        "SELECT c.*, "
        "COALESCE(string_agg(pn.phone_number, ',' ORDER BY pn.id), '') as phones "
        "FROM contacts c "
        "LEFT JOIN phone_numbers pn ON c.id = pn.contact_id "
        "WHERE c.id = :id "
        "GROUP BY c.id"
        );

    query.bindValue(":id", id);

    if (!query.exec()) {
        lastError = query.lastError().text();
        return contact;
    }

    if (query.next()) {
        contact = contactFromQuery(query);
    }

    return contact;
}

QList<Contact> DatabaseStorage::searchContacts(const QString& term) {
    QList<Contact> contacts;

    if (!db.isOpen()) {
        lastError = "Not connected to database";
        return contacts;
    }

    QSqlQuery query(db);

    // PostgreSQL search with ILIKE (case-insensitive)
    query.prepare(
        "SELECT c.*, "
        "COALESCE(string_agg(pn.phone_number, ',' ORDER BY pn.id), '') as phones "
        "FROM contacts c "
        "LEFT JOIN phone_numbers pn ON c.id = pn.contact_id "
        "WHERE c.first_name ILIKE :term OR "
        "c.last_name ILIKE :term OR "
        "c.email ILIKE :term OR "
        "pn.phone_number ILIKE :term "
        "GROUP BY c.id "
        "ORDER BY c.last_name, c.first_name"
        );

    query.bindValue(":term", QString("%%1%").arg(term));

    if (!query.exec()) {
        lastError = query.lastError().text();
        qDebug() << "Error searching contacts:" << lastError;
        return contacts;
    }

    while (query.next()) {
        contacts.append(contactFromQuery(query));
    }

    return contacts;
}

bool DatabaseStorage::syncFromList(const QList<Contact>& contacts) {
    if (!db.isOpen()) {
        lastError = "Not connected to database";
        return false;
    }

    db.transaction();

    // Clear all existing data
    QSqlQuery clearQuery(db);
    if (!clearQuery.exec("DELETE FROM phone_numbers") ||
        !clearQuery.exec("DELETE FROM contacts")) {
        lastError = clearQuery.lastError().text();
        db.rollback();
        return false;
    }

    // Reset SERIAL sequence for PostgreSQL
    clearQuery.exec("ALTER SEQUENCE phone_numbers_id_seq RESTART WITH 1");

    // Insert all contacts
    for (const Contact& contact : contacts) {
        if (!addContact(contact)) {
            db.rollback();
            return false;
        }
    }

    db.commit();
    emit dataChanged();
    return true;
}

QList<QString> DatabaseStorage::getPhoneNumbers(const QString& contactId) {
    QList<QString> phones;

    if (!db.isOpen()) {
        return phones;
    }

    QSqlQuery query(db);
    query.prepare("SELECT phone_number FROM phone_numbers WHERE contact_id = :contact_id ORDER BY id");
    query.bindValue(":contact_id", contactId);

    if (!query.exec()) {
        return phones;
    }

    while (query.next()) {
        phones.append(query.value(0).toString());
    }

    return phones;
}
