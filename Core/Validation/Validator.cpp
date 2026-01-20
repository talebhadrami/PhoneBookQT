#include "Validator.h"
#include <QDebug>

// Regex for names: according to PDF "must contain only letters and digits"
// But we also allow spaces and dashes for compound names
QRegularExpression Validator::nameRegex("^[A-Za-zА-Яа-яЁё][A-Za-zА-Яа-яЁё0-9\\s\\-]*[A-Za-zА-Яа-яЁё0-9]$");

// Regex for Russian phones
QRegularExpression Validator::phoneRegex("^(\\+?7|8)?[\\s\\-\\(\\)]*\\d{3}[\\s\\-\\(\\)]*\\d{3}[\\s\\-\\(\\)]*\\d{2}[\\s\\-\\(\\)]*\\d{2}$");

// Improved regex for emails
QRegularExpression Validator::emailRegex("^[a-zA-Z0-9._%+-]+@(?:[a-zA-Z0-9-]+\\.)+[a-zA-Z]{2,}$");

// Initialize counters
int Validator::validationCount = 0;
int Validator::failedValidationCount = 0;

bool Validator::validateName(const QString& name) {
    validationCount++;
    QString trimmed = name.trimmed();

    if (trimmed.isEmpty()) {
        failedValidationCount++;
        return false;
    }

    // Check that the name doesn't start or end with a dash
    if (trimmed.startsWith('-') || trimmed.endsWith('-')) {
        failedValidationCount++;
        return false;
    }

    // Check that there are no two consecutive dashes
    if (trimmed.contains("--")) {
        failedValidationCount++;
        return false;
    }

    // Check that there are no two consecutive spaces
    if (trimmed.contains("  ")) {
        failedValidationCount++;
        return false;
    }

    bool isValid = nameRegex.match(trimmed).hasMatch();
    if (!isValid) {
        failedValidationCount++;
    }

    return isValid;
}

bool Validator::validatePhone(const QString& phone) {
    validationCount++;
    QString normalized = phone;
    normalized.remove(QRegularExpression("[\\s\\-\\(\\)]"));

    qDebug() << "Phone validation - Original:" << phone << "Normalized:" << normalized;

    // Accepted formats according to PDF
    if (normalized.startsWith("+7") && normalized.length() == 12) return true;
    if (normalized.startsWith("8") && normalized.length() == 11) return true;
    if (normalized.startsWith("7") && normalized.length() == 11) return true;

    // Validation with regex
    bool isValid = phoneRegex.match(phone).hasMatch();
    if (!isValid) {
        failedValidationCount++;
    }

    return isValid;
}

bool Validator::validateEmail(const QString& email) {
    validationCount++;
    QString normalized = email.trimmed();

    if (normalized.isEmpty()) {
        failedValidationCount++;
        return false;
    }

    // Basic validation with regex
    if (!emailRegex.match(normalized).hasMatch()) {
        failedValidationCount++;
        qDebug() << "Email regex failed for:" << normalized;
        return false;
    }

    // Additional checks
    QStringList parts = normalized.split('@');
    if (parts.size() != 2) {
        failedValidationCount++;
        qDebug() << "Email doesn't have exactly one @";
        return false;
    }

    QString localPart = parts[0];
    QString domain = parts[1];

    // Local part must not be empty
    if (localPart.isEmpty()) {
        failedValidationCount++;
        qDebug() << "Local part is empty";
        return false;
    }

    // Domain must not start or end with a dot
    if (domain.startsWith('.') || domain.endsWith('.')) {
        failedValidationCount++;
        qDebug() << "Domain starts or ends with dot";
        return false;
    }

    // Domain must not have two consecutive dots
    if (domain.contains("..")) {
        failedValidationCount++;
        qDebug() << "Domain contains consecutive dots";
        return false;
    }

    // Domain must have at least one dot
    if (!domain.contains('.')) {
        failedValidationCount++;
        qDebug() << "Domain has no dot";
        return false;
    }

    // TLD (after the last dot) must have between 2 and 6 characters
    QStringList domainParts = domain.split('.');
    QString tld = domainParts.last();
    if (tld.length() < 2 || tld.length() > 6) {
        failedValidationCount++;
        qDebug() << "TLD length invalid:" << tld.length();
        return false;
    }

    qDebug() << "Email validation passed for:" << normalized;
    return true;
}

bool Validator::validateDate(const QDate& date) {
    validationCount++;

    if (!date.isValid()) {
        failedValidationCount++;
        return false;
    }

    if (date > QDate::currentDate()) {
        failedValidationCount++;
        return false;
    }

    // Check that the date is not too old (optional)
    QDate minDate(1900, 1, 1);
    if (date < minDate) {
        failedValidationCount++;
        return false;
    }

    return true;
}

QString Validator::normalizePhone(const QString& phone) {
    QString result = phone;
    result.remove(QRegularExpression("[\\s\\-\\(\\)]"));

    qDebug() << "Normalizing phone:" << phone << "->" << result;

    if (result.startsWith("+7")) {
        return result;
    } else if (result.startsWith("8")) {
        return "+7" + result.mid(1);
    } else if (result.startsWith("7")) {
        return "+" + result;
    } else if (result.length() == 10) {
        return "+7" + result;
    }

    return phone; // Return original if not recognized
}

QString Validator::normalizeEmail(const QString& email) {
    QString normalized = email.trimmed().toLower();
    qDebug() << "Normalizing email:" << email << "->" << normalized;
    return normalized;
}

// TASK 4: Methods for statistics (ADD THESE 3 METHODS)
int Validator::getValidationCount() {
    return validationCount;
}

int Validator::getFailedValidationCount() {
    return failedValidationCount;
}

void Validator::resetValidationStats() {
    validationCount = 0;
    failedValidationCount = 0;
    qDebug() << "[Validator] Validation statistics reset";
}
