#pragma once

#include <QMainWindow>
#include <QSortFilterProxyModel>
#include "ContactTableModel.h"
#include "Core/Storage/FileStorage.h"
#include "Core/Storage/DatabaseStorage.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class ContactDialog;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

private slots:
    void onAddContact();
    void onEditContact();
    void onDeleteContact();
    void onSearchTextChanged(const QString& text);
    void onSortColumnChanged(int index);
    void onAbout();
    void onSaveData();
    void onLoadData();
    void refreshTable();

    // Database slots
    void onSyncToDatabase();
    void onSyncFromDatabase();
    void onDatabaseStatusChanged(bool connected);

    // Task 4: Performance statistics
    void onShowStats();

    // Task 4: Reset statistics
    void onResetStats();

private:
    Ui::MainWindow* ui;
    ContactTableModel* contactModel;
    QSortFilterProxyModel* proxyModel;
    FileStorage* fileStorage;
    DatabaseStorage* dbStorage;
    ContactDialog* contactDialog;
    bool databaseEnabled;

    void setupConnections();
    void setupTable();
    void loadInitialData();
    void setupDatabase();
    void setupMenu();
};
