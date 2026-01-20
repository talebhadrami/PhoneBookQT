#pragma once

#include <QString>
#include <QDate>
#include <QList>
#include <new>  // For std::nothrow

class Contact {
public:
    // Constructors
    Contact();
    Contact(const QString& firstName, const QString& lastName,
            const QString& email, const QString& phone);

    // TASK 4: new/delete operators
    void* operator new(size_t size);
    void* operator new(size_t size, void* ptr) noexcept;  // Placement new
    void* operator new(size_t size, const std::nothrow_t&) noexcept;  // Nothrow new
    void operator delete(void* ptr) noexcept;
    void operator delete(void* ptr, size_t) noexcept;  // Sized delete (C++14)

    // TASK 4: Copy operators
    Contact(const Contact& other);  // Copy constructor
    Contact& operator=(const Contact& other);  // Assignment operator

    // TASK 4: Move operators (C++11)
    Contact(Contact&& other) noexcept;  // Move constructor
    Contact& operator=(Contact&& other) noexcept;  // Move assignment operator

    // Destructor
    ~Contact();

    // Getters
    QString getId() const { return id; }
    QString getFirstName() const { return firstName; }
    QString getLastName() const { return lastName; }
    QString getMiddleName() const { return middleName; }
    QString getAddress() const { return address; }
    QDate getBirthDate() const { return birthDate; }
    QString getEmail() const { return email; }
    QList<QString> getPhones() const { return phones; }

    // Setters
    void setFirstName(const QString& name);
    void setLastName(const QString& name);
    void setMiddleName(const QString& name);
    void setAddress(const QString& addr);
    void setBirthDate(const QDate& date);
    void setEmail(const QString& email);
    void setPhones(const QList<QString>& phones);
    void addPhone(const QString& phone);
    void removePhone(int index);

    // Validation
    bool isValid() const;
    QString getFullName() const;

    // Comparison operators for sorting
    bool operator<(const Contact& other) const;

private:
    QString id;
    QString firstName;
    QString lastName;
    QString middleName;
    QString address;
    QDate birthDate;
    QString email;
    QList<QString> phones;

    QString generateId() const;

    // For debugging (TASK 4)
    static int instanceCount;
    static int allocationCount;
    static int copyCount;
    static int moveCount;

public:
    // Statistics methods for reporting (TASK 4)
    static int getInstanceCount() { return instanceCount; }
    static int getAllocationCount() { return allocationCount; }
    static int getCopyCount() { return copyCount; }
    static int getMoveCount() { return moveCount; }
    static void resetStats();
};
