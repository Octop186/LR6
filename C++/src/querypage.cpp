#include "window.h"
#include <QComboBox>
#include <QFile>
#include <QFontDatabase>
#include <QFont>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QVariant>

QWidget *Window::createQueryPage() {
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    QHBoxLayout *controls = new QHBoxLayout;

    m_queryBox = new QComboBox(page);
    loadQueries();
    m_queryBox->addItems(m_queryTitles);

    m_runQueryButton = new QPushButton("Выполнить запрос", page);
    m_runQueryButton->setEnabled(false);
    controls->addWidget(m_queryBox, 1);
    controls->addWidget(m_runQueryButton);

    m_queryTable = new QTableWidget(page);
    m_queryTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_queryTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_queryTable->setAlternatingRowColors(true);
    m_queryTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_queryTable->horizontalHeader()->setStretchLastSection(true);

    layout->addWidget(new QLabel("Подготовленные SQL-запросы:", page));
    m_sqlPreview = new QPlainTextEdit(page);
    m_sqlPreview->setReadOnly(true);
    m_sqlPreview->setMaximumHeight(125);
    m_sqlPreview->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    layout->addLayout(controls);
    layout->addWidget(m_sqlPreview);
    layout->addWidget(m_queryTable, 1);
    connect(m_queryBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int index) {
        m_sqlPreview->setPlainText(m_queries.value(index));
        m_queryTable->setRowCount(0);
        m_queryTable->setColumnCount(0);
    });
    m_sqlPreview->setPlainText(m_queries.value(0));

    connect(m_runQueryButton, &QPushButton::clicked, this, [this] {
        executeQuery();
    });

    return page;
}

void Window::loadQueries() {
    QFile file(":/sql/queries.sql");
    if (!file.open(QIODevice::ReadOnly)) return;
    QFile titlesFile(":/sql/query_titles.txt");
    if (!titlesFile.open(QIODevice::ReadOnly)) return;
    const auto titles = QString::fromUtf8(titlesFile.readAll()).split('\n');
    for (const QString &raw : titles) {
        QString title = raw.trimmed();
        if (!title.isEmpty()) m_queryTitles.append(title);
    }
    QString sql;
    const auto lines = QString::fromUtf8(file.readAll()).split('\n');
    for (const QString &raw : lines) {
        QString line = raw.trimmed();
        if (line.isEmpty()) continue;
        sql += line + '\n';
        if (line.endsWith(';')) {
            m_queries.append(sql.trimmed());
            sql.clear();
        }
    }
    if (m_queryTitles.size() != m_queries.size()) {
        m_queryTitles.clear();
        m_queries.clear();
    }
}

void Window::executeQuery() {
    if (!m_db.connection().isOpen()) {
        setStatus("Сначала подключитесь к базе данных.");
        return;
    }

    int index = m_queryBox->currentIndex();
    if (index < 0 || index >= m_queries.size()) {
        return;
    }

    QSqlQuery query(m_db.connection());
    if (!query.exec(m_queries[index])) {
        m_queryTable->clear();
        m_queryTable->setRowCount(0);
        m_queryTable->setColumnCount(0);
        QString error = query.lastError().text();
        setStatus("Ошибка SQL-запроса: " + error);
        QMessageBox::warning(this, "Ошибка SQL-запроса", error);
        return;
    }

    QSqlRecord record = query.record();
    m_queryTable->clear();
    m_queryTable->setRowCount(0);
    m_queryTable->setColumnCount(record.count());

    QStringList headers;
    for (int column = 0; column < record.count(); ++column) {
        headers.append(record.fieldName(column));
    }
    m_queryTable->setHorizontalHeaderLabels(headers);

    int rowCount = 0;
    while (query.next()) {
        m_queryTable->insertRow(rowCount);
        for (int column = 0; column < record.count(); ++column) {
            QString value = query.value(column).isNull()
                ? QString("—")
                : query.value(column).toString();
            m_queryTable->setItem(rowCount, column, new QTableWidgetItem(value));
        }
        ++rowCount;
    }

    m_queryTable->resizeColumnsToContents();
    setStatus("SQL-запрос выполнен. Получено строк: " + QString::number(rowCount));
}

