#include "MainWindow.h"
#include "ui_MainWindow.h"
#include "ContactDialog.h"
#include "../Core/Validation/Validator.h"  //
#include <QMessageBox>
#include <QFileDialog>
#include <QSortFilterProxyModel>
#include <QHeaderView>
#include <QMenu>
#include <QToolBar>
#include <QMenuBar>
#include <QAction>
#include <QDebug>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , contactModel(new ContactTableModel(this))
    , proxyModel(new QSortFilterProxyModel(this))
    , fileStorage(new FileStorage(this))
    , dbStorage(new DatabaseStorage(this))
    , contactDialog(nullptr)
    , databaseEnabled(false) {

    ui->setupUi(this);
    setWindowTitle("Phone Directory - Qt + PostgreSQL");

    setupTable();
    setupDatabase();
    setupMenu();       // Configure menu for Task 4
    setupConnections();
    loadInitialData();
}

MainWindow::~MainWindow() {
    // Display final statistics
    qDebug() << "=== FINAL STATISTICS ===";
    qDebug() << "Contact instances:" << Contact::getInstanceCount();
    qDebug() << "Contact allocations:" << Contact::getAllocationCount();
    qDebug() << "Contact copies:" << Contact::getCopyCount();
    qDebug() << "Contact moves:" << Contact::getMoveCount();
    qDebug() << "Validations:" << Validator::getValidationCount();
    qDebug() << "Failed validations:" << Validator::getFailedValidationCount();

    delete ui;
}

void MainWindow::setupTable() {
    // Configure proxy model for filtering
    proxyModel->setSourceModel(contactModel);
    proxyModel->setFilterKeyColumn(-1); // Filter on all columns
    proxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);

    ui->tableView->setModel(proxyModel);
    ui->tableView->setSortingEnabled(true);
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->verticalHeader()->setVisible(false);

    // Hide ID column
    ui->tableView->hideColumn(ContactTableModel::COL_ID);

    // Column widths
    ui->tableView->setColumnWidth(ContactTableModel::COL_FIRST_NAME, 120);
    ui->tableView->setColumnWidth(ContactTableModel::COL_LAST_NAME, 120);
    ui->tableView->setColumnWidth(ContactTableModel::COL_MIDDLE_NAME, 120);
    ui->tableView->setColumnWidth(ContactTableModel::COL_BIRTH_DATE, 120);
    ui->tableView->setColumnWidth(ContactTableModel::COL_EMAIL, 180);
}

void MainWindow::setupDatabase() {
    qDebug() << "Initializing PostgreSQL database...";

    // Configure PostgreSQL connection
    databaseEnabled = dbStorage->connect(
        "localhost",      // host
        5433,             // port
        "phonebook",      // database
        "postgres",       // username
        "taleb42200702"   // password
        );

    if (databaseEnabled) {
        ui->statusbar->showMessage("Connected to PostgreSQL", 3000);

        // Add sync buttons to toolbar
        QToolBar* dbToolBar = addToolBar("Database");
        dbToolBar->addAction(QIcon(":/icons/database.png"), "Sync to Database",
                             this, &MainWindow::onSyncToDatabase);
        dbToolBar->addAction(QIcon(":/icons/refresh.png"), "Load from Database",
                             this, &MainWindow::onSyncFromDatabase);

        // Check if database has data
        QList<Contact> dbContacts = dbStorage->loadAllContacts();
        if (!dbContacts.isEmpty()) {
            QMessageBox::StandardButton reply = QMessageBox::question(
                this, "Data Found",
                QString("PostgreSQL database contains %1 contacts.\n"
                        "Do you want to load them?").arg(dbContacts.size()),
                QMessageBox::Yes | QMessageBox::No
                );

            if (reply == QMessageBox::Yes) {
                contactModel->setContacts(dbContacts);
                fileStorage->saveContacts(dbContacts);
                ui->statusbar->showMessage(
                    QString("Loaded %1 contacts from PostgreSQL").arg(dbContacts.size()),
                    3000
                    );
            }
        }
    } else {
        ui->statusbar->showMessage(
            "PostgreSQL not available: " + dbStorage->getLastError(),
            5000
            );
        qDebug() << "PostgreSQL connection failed:" << dbStorage->getLastError();

        // Display installation instructions
        QMessageBox::information(this, "PostgreSQL Required",
                                 "PostgreSQL is required for Task 3.\n\n"
                                 "Please install PostgreSQL and:\n"
                                 "1. Create database 'phonebook'\n"
                                 "2. Update password in DatabaseStorage::connect()\n"
                                 "3. Restart application");
    }
}

void MainWindow::setupMenu() {
    // Add a menu for Task 4 (statistics)
    QMenu* statsMenu = menuBar()->addMenu("&Statistics");

    QAction* showStatsAction = new QAction("&Show Performance Stats", this);
    showStatsAction->setShortcut(QKeySequence("Ctrl+P"));
    connect(showStatsAction, &QAction::triggered, this, &MainWindow::onShowStats);
    statsMenu->addAction(showStatsAction);

    QAction* resetStatsAction = new QAction("&Reset Statistics", this);
    connect(resetStatsAction, &QAction::triggered, this, &MainWindow::onResetStats);
    statsMenu->addAction(resetStatsAction);

    statsMenu->addSeparator();

    QAction* aboutTask4Action = new QAction("About &Task 4", this);
    connect(aboutTask4Action, &QAction::triggered, [this]() {
        QMessageBox::information(this, "Task 4 - Operators",
                                 "<h3>Task 4 Implementation</h3>"
                                 "<p>This version implements:</p>"
                                 "<ul>"
                                 "<li><b>operator new</b> and <b>operator delete</b> overloaded</li>"
                                 "<li><b>Copy constructor</b> and <b>copy assignment operator</b></li>"
                                 "<li><b>Move constructor</b> and <b>move assignment operator</b></li>"
                                 "<li>Performance statistics tracking</li>"
                                 "</ul>"
                                 "<p>Check the console output for detailed logs of allocations, copies, and moves.</p>");
    });
    statsMenu->addAction(aboutTask4Action);
}

void MainWindow::setupConnections() {
    // Buttons
    connect(ui->addButton, &QPushButton::clicked, this, &MainWindow::onAddContact);
    connect(ui->editButton, &QPushButton::clicked, this, &MainWindow::onEditContact);
    connect(ui->deleteButton, &QPushButton::clicked, this, &MainWindow::onDeleteContact);
    connect(ui->saveButton, &QPushButton::clicked, this, &MainWindow::onSaveData);
    connect(ui->loadButton, &QPushButton::clicked, this, &MainWindow::onLoadData);

    // Search
    connect(ui->searchLineEdit, &QLineEdit::textChanged,
            proxyModel, &QSortFilterProxyModel::setFilterFixedString);

    // Sort
    connect(ui->sortComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onSortColumnChanged);

    // Menu
    connect(ui->actionAbout, &QAction::triggered, this, &MainWindow::onAbout);
    connect(ui->actionExit, &QAction::triggered, this, &QWidget::close);

    // Double-click on table to edit
    connect(ui->tableView, &QTableView::doubleClicked,
            this, &MainWindow::onEditContact);

    // Database connections
    if (databaseEnabled) {
        connect(dbStorage, &DatabaseStorage::dataChanged,
                this, &MainWindow::refreshTable);
        connect(dbStorage, &DatabaseStorage::connectionStatusChanged,
                this, &MainWindow::onDatabaseStatusChanged);
    }
}

void MainWindow::loadInitialData() {
    // Load from file (as before)
    QList<Contact> contacts = fileStorage->loadContacts();
    contactModel->setContacts(contacts);

    // If PostgreSQL is available, check for conflicts
    if (databaseEnabled && !contacts.isEmpty()) {
        QList<Contact> dbContacts = dbStorage->loadAllContacts();

        if (!dbContacts.isEmpty() && dbContacts.size() != contacts.size()) {
            QMessageBox::StandardButton reply = QMessageBox::question(
                this, "Data Conflict",
                QString("Different number of contacts:\n"
                        "File: %1 contacts\n"
                        "PostgreSQL: %2 contacts\n\n"
                        "Do you want to use PostgreSQL data?")
                    .arg(contacts.size()).arg(dbContacts.size()),
                QMessageBox::Yes | QMessageBox::No  // CORRECTION: QMessageBox::No instead of QMenu::NoDefault
                );

            if (reply == QMessageBox::Yes) {
                contactModel->setContacts(dbContacts);
                fileStorage->saveContacts(dbContacts);
                contacts = dbContacts;
            }
        }
    }

    ui->statusbar->showMessage(QString("Ready - %1 contacts loaded").arg(contacts.size()));
}

void MainWindow::onAddContact() {
    if (!contactDialog) {
        contactDialog = new ContactDialog(this);
    }

    contactDialog->setWindowTitle("Add Contact");
    contactDialog->clearFields();

    if (contactDialog->exec() == QDialog::Accepted) {
        Contact contact = contactDialog->getContact();

        if (contact.isValid()) {
            // DUAL PERSISTENCE (Task 3)
            contactModel->addContact(contact);

            // 1. Save to file
            QList<Contact> allContacts = contactModel->getAllContacts();
            fileStorage->saveContacts(allContacts);

            // 2. Save to PostgreSQL database (if enabled)
            if (databaseEnabled) {
                if (dbStorage->addContact(contact)) {
                    ui->statusbar->showMessage("Contact added (file + PostgreSQL)", 3000);
                } else {
                    ui->statusbar->showMessage("Contact added to file only: " +
                                                   dbStorage->getLastError(), 5000);
                }
            } else {
                ui->statusbar->showMessage("Contact added to file", 3000);
            }
        } else {
            QMessageBox::warning(this, "Invalid Contact",
                                 "Contact data is not valid.");
        }
    }
}

void MainWindow::onEditContact() {
    QModelIndexList selected = ui->tableView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        QMessageBox::information(this, "Information",
                                 "Please select a contact to edit.");
        return;
    }

    int sourceRow = proxyModel->mapToSource(selected.first()).row();
    Contact oldContact = contactModel->getContact(sourceRow);

    if (!contactDialog) {
        contactDialog = new ContactDialog(this);
    }

    contactDialog->setWindowTitle("Edit Contact");
    contactDialog->setContact(oldContact);

    if (contactDialog->exec() == QDialog::Accepted) {
        Contact updatedContact = contactDialog->getContact();

        if (updatedContact.isValid()) {
            // DUAL PERSISTENCE (Task 3)
            contactModel->updateContact(sourceRow, updatedContact);

            // 1. Save to file
            QList<Contact> allContacts = contactModel->getAllContacts();
            fileStorage->saveContacts(allContacts);

            // 2. Update in PostgreSQL database
            if (databaseEnabled) {
                if (dbStorage->updateContact(updatedContact)) {
                    ui->statusbar->showMessage("Contact updated (file + PostgreSQL)", 3000);
                } else {
                    ui->statusbar->showMessage("Contact updated in file only: " +
                                                   dbStorage->getLastError(), 5000);
                }
            } else {
                ui->statusbar->showMessage("Contact updated in file", 3000);
            }
        }
    }
}

void MainWindow::onDeleteContact() {
    QModelIndexList selected = ui->tableView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        QMessageBox::information(this, "Information",
                                 "Please select a contact to delete.");
        return;
    }

    QMessageBox::StandardButton reply;
    reply = QMessageBox::question(this, "Confirmation",
                                  "Are you sure you want to delete this contact?\n"
                                  "This will delete from both file and PostgreSQL database.",
                                  QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        int sourceRow = proxyModel->mapToSource(selected.first()).row();
        Contact contact = contactModel->getContact(sourceRow);
        QString contactId = contact.getId();

        // DUAL DELETION (Task 3)
        contactModel->removeContact(sourceRow);

        // 1. Save file
        QList<Contact> allContacts = contactModel->getAllContacts();
        fileStorage->saveContacts(allContacts);

        // 2. Delete from PostgreSQL database
        if (databaseEnabled) {
            if (dbStorage->deleteContact(contactId)) {
                ui->statusbar->showMessage("Contact deleted (file + PostgreSQL)", 3000);
            } else {
                ui->statusbar->showMessage("Contact deleted from file only: " +
                                               dbStorage->getLastError(), 5000);
            }
        } else {
            ui->statusbar->showMessage("Contact deleted from file", 3000);
        }
    }
}

void MainWindow::onSearchTextChanged(const QString& text) {
    Q_UNUSED(text);
    // Filtering is handled automatically by proxyModel
}

void MainWindow::onSortColumnChanged(int index) {
    if (index >= 0 && index < contactModel->columnCount()) {
        contactModel->sortByColumn(index, Qt::AscendingOrder);
    }
}

void MainWindow::onAbout() {
    QMessageBox::about(this, "About Phone Directory",
                       "<h3>Phone Directory</h3>"
                       "<p><b>Version 3.0 with PostgreSQL & Operators</b></p>"
                       "<p>Academic project implementing:</p>"
                       "<ul>"
                       "<li><b>Task 1:</b> Console app with file storage</li>"
                       "<li><b>Task 2:</b> Qt GUI with QFile storage</li>"
                       "<li><b>Task 3:</b> PostgreSQL database storage</li>"
                       "<li><b>Task 4:</b> operator new, copy and move operators</li>"
                       "</ul>"
                       "<p>Dual persistence: File + PostgreSQL database</p>"
                       "<p>© 2024 - Academic Project - OOP Course</p>");
}

void MainWindow::onSaveData() {
    QString fileName = QFileDialog::getSaveFileName(this,
                                                    "Save Contacts", "",
                                                    "Text files (*.txt);;All files (*)");

    if (fileName.isEmpty()) return;

    if (fileStorage->saveContacts(contactModel->getAllContacts(), fileName)) {
        ui->statusbar->showMessage("Contacts saved to file successfully", 3000);
    } else {
        QMessageBox::critical(this, "Error",
                              "Cannot save contacts: " + fileStorage->getLastError());
    }
}

void MainWindow::onLoadData() {
    QString fileName = QFileDialog::getOpenFileName(this,
                                                    "Load Contacts", "",
                                                    "Text files (*.txt);;All files (*)");

    if (fileName.isEmpty()) return;

    QList<Contact> contacts = fileStorage->loadContacts(fileName);
    if (!fileStorage->getLastError().isEmpty() && QFile::exists(fileName)) {
        QMessageBox::critical(this, "Error",
                              "Cannot load contacts: " + fileStorage->getLastError());
        return;
    }

    contactModel->setContacts(contacts);
    ui->statusbar->showMessage(QString("Loaded %1 contacts from file").arg(contacts.size()), 3000);

    // Also sync to PostgreSQL if enabled
    if (databaseEnabled) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, "Sync to PostgreSQL",
            "Do you want to sync these contacts to the PostgreSQL database?",
            QMessageBox::Yes | QMessageBox::No
            );

        if (reply == QMessageBox::Yes) {
            dbStorage->syncFromList(contacts);
            ui->statusbar->showMessage("Contacts synced to PostgreSQL database", 3000);
        }
    }
}

void MainWindow::onSyncToDatabase() {
    if (!databaseEnabled) {
        QMessageBox::warning(this, "PostgreSQL",
                             "PostgreSQL database is not available.");
        return;
    }

    QMessageBox::StandardButton reply = QMessageBox::question(
        this, "Synchronization",
        "Do you want to sync all contacts to the PostgreSQL database?\n"
        "This will overwrite existing data in the database.",
        QMessageBox::Yes | QMessageBox::No
        );

    if (reply == QMessageBox::Yes) {
        QList<Contact> contacts = contactModel->getAllContacts();

        if (dbStorage->syncFromList(contacts)) {
            ui->statusbar->showMessage(
                QString("%1 contacts synced to PostgreSQL database").arg(contacts.size()),
                3000
                );
        } else {
            QMessageBox::critical(this, "Error",
                                  "Sync error: " + dbStorage->getLastError());
        }
    }
}

void MainWindow::onSyncFromDatabase() {
    if (!databaseEnabled) {
        QMessageBox::warning(this, "PostgreSQL",
                             "PostgreSQL database is not available.");
        return;
    }

    QMessageBox::StandardButton reply = QMessageBox::question(
        this, "Load from PostgreSQL",
        "Do you want to load all contacts from the PostgreSQL database?\n"
        "This will replace current contacts.",
        QMessageBox::Yes | QMessageBox::No
        );

    if (reply == QMessageBox::Yes) {
        QList<Contact> dbContacts = dbStorage->loadAllContacts();

        if (!dbContacts.isEmpty()) {
            contactModel->setContacts(dbContacts);

            // Also save to file
            fileStorage->saveContacts(dbContacts);

            ui->statusbar->showMessage(
                QString("Loaded %1 contacts from PostgreSQL database").arg(dbContacts.size()),
                3000
                );
        } else {
            ui->statusbar->showMessage("PostgreSQL database is empty", 3000);
        }
    }
}

void MainWindow::onDatabaseStatusChanged(bool connected) {
    databaseEnabled = connected;

    QString status = connected ?
                         "Connected to PostgreSQL" :
                         "Disconnected from PostgreSQL";

    ui->statusbar->showMessage(status, 3000);
}

void MainWindow::refreshTable() {
    contactModel->setContacts(contactModel->getAllContacts());
}

// TASK 4: Method to display statistics
void MainWindow::onShowStats() {
    int totalValidations = Validator::getValidationCount();
    int failedValidations = Validator::getFailedValidationCount();
    int successValidations = totalValidations - failedValidations;
    double successRate = totalValidations > 0 ?
                             (100.0 * successValidations / totalValidations) : 0;

    QString stats = QString(
                        "<html><body style='font-family: Arial;'>"
                        "<h2 style='color: #2c3e50;'>Performance Statistics - Task 4</h2>"

                        "<h3 style='color: #3498db;'>Memory Management Operators</h3>"
                        "<table border='1' cellpadding='5' style='border-collapse: collapse; width: 100%;'>"
                        "<tr style='background-color: #f2f2f2;'>"
                        "<th>Metric</th><th>Count</th><th>Description</th>"
                        "</tr>"
                        "<tr><td><b>Current Contact Instances</b></td><td>%1</td><td>Objects currently in memory</td></tr>"
                        "<tr><td><b>Total Allocations (operator new)</b></td><td>%2</td><td>Times operator new was called</td></tr>"
                        "<tr><td><b>Copy Operations</b></td><td>%3</td><td>Copy constructors + assignments</td></tr>"
                        "<tr><td><b>Move Operations</b></td><td>%4</td><td>Move constructors + assignments</td></tr>"
                        "<tr><td><b>Copy/Move Ratio</b></td><td>%5:1</td><td>Copies per move (lower is better)</td></tr>"
                        "</table>"

                        "<h3 style='color: #3498db; margin-top: 20px;'>Data Validation</h3>"
                        "<table border='1' cellpadding='5' style='border-collapse: collapse; width: 100%;'>"
                        "<tr style='background-color: #f2f2f2;'>"
                        "<th>Metric</th><th>Count</th><th>Rate</th>"
                        "</tr>"
                        "<tr><td><b>Total Validations</b></td><td>%6</td><td>100%</td></tr>"
                        "<tr><td><b>Successful Validations</b></td><td>%7</td><td>%9%</td></tr>"
                        "<tr><td><b>Failed Validations</b></td><td>%8</td><td>%10%</td></tr>"
                        "</table>"

                        "<h3 style='color: #3498db; margin-top: 20px;'>Application State</h3>"
                        "<ul style='list-style-type: none; padding-left: 0;'>"
                        "<li> <b>Contacts in memory:</b> %11</li>"
                        "<li> <b>File storage:</b> Active</li>"
                        "<li> <b>PostgreSQL database:</b> %12</li>"
                        "<li> <b>Performance optimization:</b> %13</li>"
                        "</ul>"

                        "<hr style='margin: 20px 0;'>"
                        "<p style='font-size: 12px; color: #7f8c8d;'>"
                        "Task 4 Implementation: operator new, copy operators, move operators"
                        "</p>"
                        "</body></html>"
                        )
                        .arg(Contact::getInstanceCount())
                        .arg(Contact::getAllocationCount())
                        .arg(Contact::getCopyCount())
                        .arg(Contact::getMoveCount())
                        .arg(Contact::getMoveCount() > 0 ? Contact::getCopyCount() / Contact::getMoveCount() : Contact::getCopyCount())
                        .arg(totalValidations)
                        .arg(successValidations)
                        .arg(failedValidations)
                        .arg(QString::number(successRate, 'f', 1))
                        .arg(QString::number(100.0 - successRate, 'f', 1))
                        .arg(contactModel->rowCount())
                        .arg(databaseEnabled ? " Connected" : " Disconnected")
                        .arg(Contact::getMoveCount() > Contact::getCopyCount() ? "Good (more moves than copies)" :
                                 Contact::getMoveCount() > 0 ? "Moderate" : "Needs optimization");

    QMessageBox msgBox(this);
    msgBox.setWindowTitle("Performance Statistics - Task 4");
    msgBox.setTextFormat(Qt::RichText);
    msgBox.setText(stats);
    msgBox.setStandardButtons(QMessageBox::Ok);

    // Add a button to reset statistics
    QPushButton* resetButton = msgBox.addButton("Reset Statistics", QMessageBox::ActionRole);
    connect(resetButton, &QPushButton::clicked, this, &MainWindow::onResetStats);

    msgBox.exec();
}

// TASK 4: Method to reset statistics
void MainWindow::onResetStats() {
    Contact::resetStats();
    Validator::resetValidationStats();

    ui->statusbar->showMessage("Statistics reset", 2000);
    qDebug() << "=== STATISTICS RESET ===";

    // Display a confirmation message
    QMessageBox::information(this, "Statistics Reset",
                             "All performance statistics have been reset to zero.\n\n"
                             "New operations will be tracked from now on.");
}
