#include "Contact.h"
#include <QDateTime>
#include <QUuid>
#include <QDebug>
#include <new>  // For std::nothrow

// Initialize static counters
int Contact::instanceCount = 0;
int Contact::allocationCount = 0;
int Contact::copyCount = 0;
int Contact::moveCount = 0;

Contact::Contact() : birthDate(QDate::currentDate()) {
    id = generateId();
    instanceCount++;
    qDebug() << "[Contact] Default constructor. Instances:" << instanceCount;
}

Contact::Contact(const QString& firstName, const QString& lastName,
                 const QString& email, const QString& phone)
    : birthDate(QDate::currentDate()), firstName(firstName),
    lastName(lastName), email(email) {
    id = generateId();
    if (!phone.isEmpty()) {
        phones.append(phone);
    }
    instanceCount++;
    qDebug() << "[Contact] Parameterized constructor. Instances:" << instanceCount;
}

// TASK 4: Standard operator new
void* Contact::operator new(size_t size) {
    allocationCount++;
    qDebug() << "[Contact::operator new] Allocating" << size << "bytes. "
             << "Total allocations:" << allocationCount;
    void* ptr = ::operator new(size);
    return ptr;
}

// TASK 4: Placement new (used by Qt containers)
void* Contact::operator new(size_t size, void* ptr) noexcept {
    qDebug() << "[Contact::operator new placement] Using pre-allocated memory";
    return ptr;
}

// TASK 4: Nothrow new
void* Contact::operator new(size_t size, const std::nothrow_t&) noexcept {
    allocationCount++;
    qDebug() << "[Contact::operator new nothrow] Allocating" << size << "bytes";
    return ::operator new(size, std::nothrow);
}

// TASK 4: Standard operator delete
void Contact::operator delete(void* ptr) noexcept {
    qDebug() << "[Contact::operator delete] Freeing memory";
    ::operator delete(ptr);
}

// TASK 4: Sized delete (C++14)
void Contact::operator delete(void* ptr, size_t) noexcept {
    qDebug() << "[Contact::operator delete sized] Freeing memory";
    ::operator delete(ptr);
}

// TASK 4: Copy constructor
Contact::Contact(const Contact& other)
    : id(other.id),
    firstName(other.firstName),
    lastName(other.lastName),
    middleName(other.middleName),
    address(other.address),
    birthDate(other.birthDate),
    email(other.email),
    phones(other.phones) {
    instanceCount++;
    copyCount++;
    qDebug() << "[Contact] Copy constructor called for" << firstName << lastName
             << "Copies:" << copyCount << "Instances:" << instanceCount;
}

// TASK 4: Copy assignment operator
Contact& Contact::operator=(const Contact& other) {
    qDebug() << "[Contact] Copy assignment operator called for" << firstName << lastName;

    if (this != &other) {
        id = other.id;
        firstName = other.firstName;
        lastName = other.lastName;
        middleName = other.middleName;
        address = other.address;
        birthDate = other.birthDate;
        email = other.email;
        phones = other.phones;
        copyCount++;
    }
    return *this;
}

// TASK 4: Move constructor
Contact::Contact(Contact&& other) noexcept
    : id(std::move(other.id)),
    firstName(std::move(other.firstName)),
    lastName(std::move(other.lastName)),
    middleName(std::move(other.middleName)),
    address(std::move(other.address)),
    birthDate(std::move(other.birthDate)),
    email(std::move(other.email)),
    phones(std::move(other.phones)) {
    instanceCount++;
    moveCount++;

    // Reset source object
    other.id = "";
    other.firstName = "";
    other.lastName = "";
    other.middleName = "";
    other.address = "";
    other.birthDate = QDate();
    other.email = "";
    other.phones.clear();

    qDebug() << "[Contact] Move constructor called. "
             << "Moves:" << moveCount << "Instances:" << instanceCount;
}

// TASK 4: Move assignment operator
Contact& Contact::operator=(Contact&& other) noexcept {
    qDebug() << "[Contact] Move assignment operator called";

    if (this != &other) {
        // Release current resources if necessary
        phones.clear();

        // Move resources
        id = std::move(other.id);
        firstName = std::move(other.firstName);
        lastName = std::move(other.lastName);
        middleName = std::move(other.middleName);
        address = std::move(other.address);
        birthDate = std::move(other.birthDate);
        email = std::move(other.email);
        phones = std::move(other.phones);

        // Reset source object
        other.id = "";
        other.firstName = "";
        other.lastName = "";
        other.middleName = "";
        other.address = "";
        other.birthDate = QDate();
        other.email = "";
        other.phones.clear();

        moveCount++;
    }
    return *this;
}

// Destructor
Contact::~Contact() {
    instanceCount--;
    qDebug() << "[Contact] Destructor called. Instances:" << instanceCount;
}

void Contact::resetStats() {
    instanceCount = 0;
    allocationCount = 0;
    copyCount = 0;
    moveCount = 0;
    qDebug() << "[Contact] Statistics reset";
}

void Contact::setFirstName(const QString& name) {
    firstName = name.trimmed();
}

void Contact::setLastName(const QString& name) {
    lastName = name.trimmed();
}

void Contact::setMiddleName(const QString& name) {
    middleName = name.trimmed();
}

void Contact::setAddress(const QString& addr) {
    address = addr.trimmed();
}

void Contact::setBirthDate(const QDate& date) {
    if (date.isValid() && date < QDate::currentDate()) {
        birthDate = date;
    }
}

void Contact::setEmail(const QString& email) {
    this->email = email.trimmed();
}

void Contact::setPhones(const QList<QString>& phones) {
    this->phones = phones;
}

void Contact::addPhone(const QString& phone) {
    if (!phone.trimmed().isEmpty()) {
        phones.append(phone.trimmed());
    }
}

void Contact::removePhone(int index) {
    if (index >= 0 && index < phones.size()) {
        phones.removeAt(index);
    }
}

bool Contact::isValid() const {
    return !firstName.isEmpty() && !lastName.isEmpty() && !email.isEmpty() && !phones.isEmpty();
}

QString Contact::getFullName() const {
    return lastName + " " + firstName + (middleName.isEmpty() ? "" : " " + middleName);
}

bool Contact::operator<(const Contact& other) const {
    if (lastName != other.lastName) {
        return lastName < other.lastName;
    }
    return firstName < other.firstName;
}

QString Contact::generateId() const {
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}
