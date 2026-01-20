#pragma once

#include <QAbstractTableModel>
#include <QList>
#include "Core/Contact.h"

class ContactTableModel : public QAbstractTableModel {
    Q_OBJECT

public:
    enum Column {
        COL_ID,
        COL_FIRST_NAME,
        COL_LAST_NAME,
        COL_MIDDLE_NAME,
        COL_ADDRESS,
        COL_BIRTH_DATE,
        COL_EMAIL,
        COL_PHONES,
        COL_COUNT
    };

    explicit ContactTableModel(QObject* parent = nullptr);

    // QAbstractTableModel implementation
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

    // Data manipulation methods
    void setContacts(const QList<Contact>& contacts);
    void addContact(const Contact& contact);
    void updateContact(int row, const Contact& contact);
    void removeContact(int row);
    Contact getContact(int row) const;
    QList<Contact> getAllContacts() const { return contacts; }

    // Sorting
    void sortByColumn(int column, Qt::SortOrder order = Qt::AscendingOrder);

private:
    QList<Contact> contacts;
};
