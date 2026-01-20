QT += core gui widgets sql  # ← Ajouter 'sql' ici

# ... reste de votre fichier .pro existant ...
SOURCES += \
    Core/Contact.cpp \
    Core/Validation/Validator.cpp \
    Core/Storage/FileStorage.cpp \
    Core/Storage/DatabaseStorage.cpp \  # ← AJOUT
    GUI/ContactTableModel.cpp \
    GUI/ContactDialog.cpp \
    GUI/MainWindow.cpp \
    main.cpp

HEADERS += \
    Core/Contact.h \
    Core/Validation/Validator.h \
    Core/Storage/FileStorage.h \
    Core/Storage/DatabaseStorage.h \  # ← AJOUT
    GUI/ContactTableModel.h \
    GUI/ContactDialog.h \
    GUI/MainWindow.h
