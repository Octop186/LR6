#include "window.h"
#include <QComboBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

Window::Window() {
    setWindowTitle("Прокат спортивного инвентаря");
    resize(1100, 650);

    QWidget *central = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(central);

    QHBoxLayout *topLayout = new QHBoxLayout;
    m_connectButton = new QPushButton("Подключиться к PostgreSQL", this);
    m_status = new QLabel(QString("Нет подключения к базе %1.").arg(m_db.connection().databaseName()), this);
    topLayout->addWidget(m_connectButton);
    topLayout->addWidget(m_status, 1);

    m_tabs = new QTabWidget(this);
    m_tabs->addTab(createTablePage("Производители", Manufacturers), "Производители");
    m_tabs->addTab(createTablePage("Категории", Categories), "Категории");
    m_tabs->addTab(createTablePage("Инвентарь", Equipment), "Инвентарь");
    m_tabs->addTab(createTablePage("Клиенты", Customers), "Клиенты");
    m_tabs->addTab(createTablePage("Аренда", Rentals), "Аренда");
    m_tabs->addTab(createQueryPage(), "SQL-запросы");

    m_tabs->setEnabled(false);
    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(m_tabs, 1);
    setCentralWidget(central);

    connect(m_connectButton, &QPushButton::clicked, this, [this] {
        connectDatabase();
    });
}

void Window::connectDatabase() {
    if (m_db.connection().isOpen()) {
        setStatus(QString("Уже подключено к базе %1.").arg(m_db.connection().databaseName()));
        return;
    }

    bool ok = false;
    QString password = QInputDialog::getText(
        this,
        "Подключение к PostgreSQL",
        QString("Пароль пользователя %1:").arg(m_db.connection().userName()),
        QLineEdit::Password,
        QString(),
        &ok
    );

    if (!ok) {
        return;
    }

    if (!m_db.open(password)) {
        setStatus("Ошибка подключения: " + m_db.error());
        QMessageBox::critical(this, "Ошибка подключения", m_db.error());
        return;
    }

    setupModels();
    if (!m_modelsReady) {
        m_db.connection().close();
        return;
    }

    m_tabs->setEnabled(true);

    m_runQueryButton->setEnabled(m_queries.size() == 10);
    m_connectButton->setEnabled(false);
    if (m_queries.size() != 10)
        setStatus("Таблицы загружены, но не удалось прочитать все SQL-запросы.");
    else
        setStatus("Подключено к PostgreSQL. Таблицы загружены.");
}

void Window::setStatus(const QString &text) {
    m_status->setText(text);
}
