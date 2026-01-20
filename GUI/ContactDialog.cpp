#include "ContactDialog.h"
#include "ui_ContactDialog.h"
#include "../Core/Validation/Validator.h"
#include <QMessageBox>
#include <QDateEdit>
#include <QDebug>

ContactDialog::ContactDialog(QWidget* parent)
    : QDialog(parent)
    , ui(new Ui::ContactDialog) {

    ui->setupUi(this);
    qDebug() << "ContactDialog created";

    // Configure calendar
    ui->birthDateEdit->setDate(QDate::currentDate().addYears(-20));
    ui->birthDateEdit->setCalendarPopup(true);
    ui->birthDateEdit->setMaximumDate(QDate::currentDate());

    setupConnections();
    validateFields(); // Initial validation
}

ContactDialog::~ContactDialog() {
    delete ui;
}

void ContactDialog::setupConnections() {
    qDebug() << "Setting up connections";

    connect(ui->addPhoneButton, &QPushButton::clicked, this, &ContactDialog::onAddPhone);
    connect(ui->removePhoneButton, &QPushButton::clicked, this, &ContactDialog::onRemovePhone);

    // Connect button box
    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &ContactDialog::onOkClicked);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &ContactDialog::reject);

    // Real-time validation
    connect(ui->firstNameEdit, &QLineEdit::textChanged, this, &ContactDialog::validateFields);
    connect(ui->lastNameEdit, &QLineEdit::textChanged, this, &ContactDialog::validateFields);
    connect(ui->emailEdit, &QLineEdit::textChanged, this, &ContactDialog::validateFields);
    connect(ui->phoneEdit, &QLineEdit::textChanged, this, &ContactDialog::validateFields);
}

void ContactDialog::onOkClicked() {
    qDebug() << "OK button clicked, performing final validation";

    // Check required fields
    if (ui->firstNameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Error", "First name is required.");
        ui->firstNameEdit->setFocus();
        return;
    }

    if (ui->lastNameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Error", "Last name is required.");
        ui->lastNameEdit->setFocus();
        return;
    }

    if (ui->emailEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Error", "Email is required.");
        ui->emailEdit->setFocus();
        return;
    }

    // Validate names with regex
    if (!Validator::validateName(ui->firstNameEdit->text())) {
        QMessageBox::warning(this, "Error",
                             "Invalid first name.\n"
                             "Must start with letter, can contain letters, digits, hyphen, space.\n"
                             "Cannot start or end with hyphen.");
        ui->firstNameEdit->setFocus();
        return;
    }

    if (!Validator::validateName(ui->lastNameEdit->text())) {
        QMessageBox::warning(this, "Error",
                             "Invalid last name.\n"
                             "Must start with letter, can contain letters, digits, hyphen, space.\n"
                             "Cannot start or end with hyphen.");
        ui->lastNameEdit->setFocus();
        return;
    }

    if (!ui->middleNameEdit->text().isEmpty() &&
        !Validator::validateName(ui->middleNameEdit->text())) {
        QMessageBox::warning(this, "Error", "Invalid middle name.");
        ui->middleNameEdit->setFocus();
        return;
    }

    // Validate email
    if (!Validator::validateEmail(ui->emailEdit->text())) {
        QMessageBox::warning(this, "Error",
                             "Invalid email format.\n"
                             "Example: user@domain.com");
        ui->emailEdit->setFocus();
        return;
    }

    // Check if at least one phone number exists
    bool hasValidPhone = false;
    QString firstPhone = "";

    // Check phone in edit field
    if (!ui->phoneEdit->text().trimmed().isEmpty()) {
        if (Validator::validatePhone(ui->phoneEdit->text())) {
            hasValidPhone = true;
            firstPhone = ui->phoneEdit->text();
        }
    }

    // Check phones in list
    for (int i = 0; i < ui->phoneListWidget->count(); ++i) {
        QString phone = ui->phoneListWidget->item(i)->text();
        if (!phone.trimmed().isEmpty() && Validator::validatePhone(phone)) {
            hasValidPhone = true;
            if (firstPhone.isEmpty()) {
                firstPhone = phone;
            }
        }
    }

    if (!hasValidPhone) {
        QMessageBox::warning(this, "Error",
                             "At least one valid phone number is required.\n"
                             "Accepted formats:\n"
                             "+78121234567\n"
                             "88121234567\n"
                             "+7(812)1234567\n"
                             "8(812)1234567\n"
                             "+7(812)123-45-67\n"
                             "8(812)123-45-67");
        ui->phoneEdit->setFocus();
        return;
    }

    // Validate birth date
    if (!Validator::validateDate(ui->birthDateEdit->date())) {
        QMessageBox::warning(this, "Error",
                             "Invalid birth date.\n"
                             "Date must be valid and not in the future.");
        ui->birthDateEdit->setFocus();
        return;
    }

    qDebug() << "All validations passed, accepting dialog";
    QDialog::accept(); // This closes the dialog
}

void ContactDialog::setContact(const Contact& contact) {
    currentContact = contact;

    ui->firstNameEdit->setText(contact.getFirstName());
    ui->lastNameEdit->setText(contact.getLastName());
    ui->middleNameEdit->setText(contact.getMiddleName());
    ui->addressEdit->setText(contact.getAddress());
    ui->birthDateEdit->setDate(contact.getBirthDate());
    ui->emailEdit->setText(contact.getEmail());

    updatePhoneList();

    // If contact has phones, fill the first one
    if (!contact.getPhones().isEmpty()) {
        ui->phoneEdit->setText(contact.getPhones().first());
    }
}

Contact ContactDialog::getContact() const {
    // Trouver le premier téléphone valide
    QString firstPhone = "";

    // Chercher d'abord dans l'edit field
    if (!ui->phoneEdit->text().trimmed().isEmpty() &&
        Validator::validatePhone(ui->phoneEdit->text())) {
        firstPhone = Validator::normalizePhone(ui->phoneEdit->text().trimmed());
    }
    // Sinon chercher dans la liste
    else {
        for (int i = 0; i < ui->phoneListWidget->count(); ++i) {
            QString phone = ui->phoneListWidget->item(i)->text();
            if (!phone.trimmed().isEmpty() && Validator::validatePhone(phone)) {
                firstPhone = Validator::normalizePhone(phone.trimmed());
                break;
            }
        }
    }

    // Créer le contact avec les données validées
    Contact contact(ui->firstNameEdit->text().trimmed(),
                    ui->lastNameEdit->text().trimmed(),
                    Validator::normalizeEmail(ui->emailEdit->text().trimmed()),
                    firstPhone);

    contact.setMiddleName(ui->middleNameEdit->text().trimmed());
    contact.setAddress(ui->addressEdit->toPlainText().trimmed());
    contact.setBirthDate(ui->birthDateEdit->date());

    // Ajouter les autres téléphones (normalisés)
    for (int i = 0; i < ui->phoneListWidget->count(); ++i) {
        QString phone = ui->phoneListWidget->item(i)->text();
        if (!phone.trimmed().isEmpty() && Validator::validatePhone(phone)) {
            QString normalizedPhone = Validator::normalizePhone(phone.trimmed());
            // Ne pas ajouter le premier téléphone en double
            if (normalizedPhone != firstPhone) {
                contact.addPhone(normalizedPhone);
            }
        }
    }

    qDebug() << "Created contact:" << contact.getFullName()
             << "Email:" << contact.getEmail()
             << "Phones:" << contact.getPhones();

    return contact;
}

void ContactDialog::clearFields() {
    ui->firstNameEdit->clear();
    ui->lastNameEdit->clear();
    ui->middleNameEdit->clear();
    ui->addressEdit->clear();
    ui->birthDateEdit->setDate(QDate::currentDate().addYears(-20));
    ui->emailEdit->clear();
    ui->phoneEdit->clear();
    ui->phoneListWidget->clear();
}

void ContactDialog::onAddPhone() {
    QString phone = ui->phoneEdit->text().trimmed();
    if (phone.isEmpty()) {
        QMessageBox::warning(this, "Warning",
                             "Please enter a phone number.");
        return;
    }

    if (!Validator::validatePhone(phone)) {
        QMessageBox::warning(this, "Warning",
                             "Invalid phone number. Accepted formats:\n"
                             "+78121234567\n"
                             "88121234567\n"
                             "+7(812)1234567\n"
                             "8(812)1234567\n"
                             "+7(812)123-45-67\n"
                             "8(812)123-45-67");
        return;
    }

    QString normalizedPhone = Validator::normalizePhone(phone);
    ui->phoneListWidget->addItem(normalizedPhone);
    ui->phoneEdit->clear();
    ui->phoneEdit->setFocus();
}

void ContactDialog::onRemovePhone() {
    int row = ui->phoneListWidget->currentRow();
    if (row >= 0) {
        delete ui->phoneListWidget->takeItem(row);
    }
}

void ContactDialog::updatePhoneList() {
    ui->phoneListWidget->clear();

    for (const QString& phone : currentContact.getPhones()) {
        ui->phoneListWidget->addItem(phone);
    }
}

void ContactDialog::validateFields() {
    bool isValid = true;
    QString styleError = "border: 2px solid red;";
    QString styleNormal = "";

    // First name validation
    if (!Validator::validateName(ui->firstNameEdit->text())) {
        ui->firstNameEdit->setStyleSheet(styleError);
        isValid = false;
    } else {
        ui->firstNameEdit->setStyleSheet(styleNormal);
    }

    // Last name validation
    if (!Validator::validateName(ui->lastNameEdit->text())) {
        ui->lastNameEdit->setStyleSheet(styleError);
        isValid = false;
    } else {
        ui->lastNameEdit->setStyleSheet(styleNormal);
    }

    // Middle name validation (optional)
    if (!ui->middleNameEdit->text().isEmpty() &&
        !Validator::validateName(ui->middleNameEdit->text())) {
        ui->middleNameEdit->setStyleSheet(styleError);
        isValid = false;
    } else {
        ui->middleNameEdit->setStyleSheet(styleNormal);
    }

    // Email validation
    if (!Validator::validateEmail(ui->emailEdit->text())) {
        ui->emailEdit->setStyleSheet(styleError);
        isValid = false;
    } else {
        ui->emailEdit->setStyleSheet(styleNormal);
    }

    // Enable/disable OK button
    QPushButton* okButton = ui->buttonBox->button(QDialogButtonBox::Ok);
    if (okButton) {
        okButton->setEnabled(isValid);
    }
}
