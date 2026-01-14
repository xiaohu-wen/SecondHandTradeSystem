QT       += core gui widgets sql

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    chatdialog.cpp \
    dbhelper.cpp \
    dbworkerthread.cpp \
    goodsdetaildialog.cpp \
    goodseditdialog.cpp \
    goodsmodel.cpp \
    main.cpp \
    maininterface.cpp \
    mainwindow.cpp \
    mycenterwindow.cpp \
    publishgoods.cpp

HEADERS += \
    chatdialog.h \
    dbhelper.h \
    dbworkerthread.h \
    goodsdetaildialog.h \
    goodseditdialog.h \
    goodsmodel.h \
    maininterface.h \
    mainwindow.h \
    mycenterwindow.h \
    publishgoods.h

FORMS += \
    maininterface.ui \
    mainwindow.ui \
    publishgoods.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
