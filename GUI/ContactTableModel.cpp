#include "ContactTableModel.h"
#include <QFont>
#include <QBrush>

ContactTableModel::ContactTableModel(QObject* parent)
    : QAbstractTableModel(parent) {}

int ContactTableModel::rowCount(const QModelIndex& parent) const {
    Q_UNUSED(parent);
    return contacts.size();
}

int ContactTableModel::columnCount(const QModelIndex& parent) const {
    Q_UNUSED(parent);
    return COL_COUNT;
}

QVariant ContactTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= contacts.size()) {
        return QVariant();
    }

    const Contact& contact = contacts[index.row()];

    if (role == Qt::DisplayRole || role == Qt::EditRole) {
        switch (index.column()) {
        case COL_FIRST_NAME: return contact.getFirstName();
        case COL_LAST_NAME: return contact.getLastName();
        case COL_MIDDLE_NAME: return contact.getMiddleName();
        case COL_ADDRESS: return contact.getAddress();
        case COL_BIRTH_DATE: return contact.getBirthDate().toString("dd.MM.yyyy");
        case COL_EMAIL: return contact.getEmail();
        case COL_PHONES: return contact.getPhones().join(", ");
        case COL_ID: return contact.getId();
        default: return QVariant();
        }
    }

    if (role == Qt::FontRole) {
        QFont font;
        font.setPointSize(10);
        return font;
    }

    if (role == Qt::TextAlignmentRole) {
        return Qt::AlignLeft;
    }

    return QVariant();
}

QVariant ContactTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role == Qt::DisplayRole && orientation == Qt::Horizontal) {
        switch (section) {
        case COL_FIRST_NAME: return "First Name";
        case COL_LAST_NAME: return "Last Name";
        case COL_MIDDLE_NAME: return "Middle Name";
        case COL_ADDRESS: return "Address";
        case COL_BIRTH_DATE: return "Birth Date";
        case COL_EMAIL: return "Email";
        case COL_PHONES: return "Phone Numbers";
        case COL_ID: return "ID";
        default: return QVariant();
        }
    }

    if (role == Qt::FontRole) {
        QFont font;
        font.setBold(true);
        font.setPointSize(10);
        return font;
    }

    return QVariant();
}

void ContactTableModel::setContacts(const QList<Contact>& newContacts) {
    beginResetModel();
    contacts = newContacts;
    endResetModel();
}

void ContactTableModel::addContact(const Contact& contact) {
    beginInsertRows(QModelIndex(), contacts.size(), contacts.size());
    contacts.append(contact);
    endInsertRows();
}

void ContactTableModel::updateContact(int row, const Contact& contact) {
    if (row < 0 || row >= contacts.size()) return;

    contacts[row] = contact;
    QModelIndex topLeft = index(row, 0);
    QModelIndex bottomRight = index(row, columnCount() - 1);
    emit dataChanged(topLeft, bottomRight);
}

void ContactTableModel::removeContact(int row) {
    if (row < 0 || row >= contacts.size()) return;

    beginRemoveRows(QModelIndex(), row, row);
    contacts.removeAt(row);
    endRemoveRows();
}

Contact ContactTableModel::getContact(int row) const {
    if (row < 0 || row >= contacts.size()) {
        return Contact();
    }
    return contacts[row];
}

void ContactTableModel::sortByColumn(int column, Qt::SortOrder order) {
    // Custom sorting based on column
    std::sort(contacts.begin(), contacts.end(),
              [column, order](const Contact& a, const Contact& b) {
                  bool lessThan;
                  switch (column) {
                  case COL_FIRST_NAME:
                      lessThan = a.getFirstName() < b.getFirstName();
                      break;
                  case COL_LAST_NAME:
                      lessThan = a.getLastName() < b.getLastName();
                      break;
                  case COL_EMAIL:
                      lessThan = a.getEmail() < b.getEmail();
                      break;
                  case COL_BIRTH_DATE:
                      lessThan = a.getBirthDate() < b.getBirthDate();
                      break;
                  default:
                      lessThan = a.getLastName() < b.getLastName();
                  }
                  return order == Qt::AscendingOrder ? lessThan : !lessThan;
              });

    // Notify view that data changed
    QModelIndex topLeft = index(0, 0);
    QModelIndex bottomRight = index(rowCount() - 1, columnCount() - 1);
    emit dataChanged(topLeft, bottomRight);
}
