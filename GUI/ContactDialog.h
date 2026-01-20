#pragma once

#include <QDialog>
#include "Core/Contact.h"

namespace Ui {
class ContactDialog;
}

class ContactDialog : public QDialog {
    Q_OBJECT

public:
    explicit ContactDialog(QWidget* parent = nullptr);
    ~ContactDialog();

    void setContact(const Contact& contact);
    Contact getContact() const;
    void clearFields();

private slots:
    void onAddPhone();
    void onRemovePhone();
    void validateFields();
    void onOkClicked();  //   accept() -> onOkClicked()

private:
    Ui::ContactDialog* ui;
    Contact currentContact;

    void setupConnections();
    void updatePhoneList();
};
