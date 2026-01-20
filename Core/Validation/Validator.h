#pragma once

#include <QString>
#include <QDate>
#include <QRegularExpression>

class Validator {
public:
    static bool validateName(const QString& name);
    static bool validatePhone(const QString& phone);
    static bool validateEmail(const QString& email);
    static bool validateDate(const QDate& date);

    static QString normalizePhone(const QString& phone);
    static QString normalizeEmail(const QString& email);


    static int getValidationCount();
    static int getFailedValidationCount();
    static void resetValidationStats();

private:
    // Regex patterns
    static QRegularExpression nameRegex;
    static QRegularExpression phoneRegex;
    static QRegularExpression emailRegex;

    // Statistics
    static int validationCount;
    static int failedValidationCount;
};
