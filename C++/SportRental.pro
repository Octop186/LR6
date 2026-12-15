QT += widgets sql
CONFIG += c++17
TEMPLATE = app
TARGET = sport_rental

SOURCES += src/main.cpp \
           src/window.cpp \
           src/tables.cpp \
           src/querypage.cpp \
           src/db.cpp
HEADERS += src/window.h src/db.h
RESOURCES += resources.qrc
DISTFILES += sql/create.sql sql/queries.sql sql/query_titles.txt README.md
