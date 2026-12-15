#include "window.h"
#include <QDate>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QItemSelectionModel>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlRecord>
#include <QSqlRelation>
#include <QSqlRelationalDelegate>
#include <QSqlRelationalTableModel>
#include <QSqlTableModel>
#include <QTableView>
#include <QVBoxLayout>
#include <QVariant>

QWidget *Window::createTablePage(const QString &title, int tableIndex) {
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    QHBoxLayout *buttons = new QHBoxLayout;

    QPushButton *addButton = new QPushButton("Добавить", page);
    QPushButton *deleteButton = new QPushButton("Удалить выбранную", page);
    QPushButton *saveButton = new QPushButton("Сохранить изменения", page);
    QPushButton *cancelButton = new QPushButton("Отменить изменения", page);

    buttons->addWidget(addButton);
    buttons->addWidget(deleteButton);
    buttons->addWidget(saveButton);
    buttons->addWidget(cancelButton);
    QPushButton *refreshButton = new QPushButton("Обновить", page);
    buttons->addWidget(refreshButton);
    buttons->addStretch();

    QTableView *view = new QTableView(page);
    view->setSelectionBehavior(QAbstractItemView::SelectRows);
    view->setSelectionMode(QAbstractItemView::SingleSelection);
    view->setAlternatingRowColors(true);
    view->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    view->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    view->horizontalHeader()->setStretchLastSection(true);

    QLabel *hint = new QLabel(
        "Для изменения значения дважды щёлкните по ячейке. "
        "После редактирования нажмите «Сохранить изменения».", page);
    hint->setWordWrap(true);

    layout->addWidget(new QLabel(title, page));
    layout->addLayout(buttons);
    layout->addWidget(view, 1);
    layout->addWidget(hint);

    m_views.append(view);

    connect(addButton, &QPushButton::clicked, this, [this, tableIndex] {
        addRecord(tableIndex);
    });
    connect(deleteButton, &QPushButton::clicked, this, [this, tableIndex] {
        deleteRecord(tableIndex);
    });
    connect(saveButton, &QPushButton::clicked, this, [this, tableIndex] {
        saveChanges(tableIndex);
    });
    connect(cancelButton, &QPushButton::clicked, this, [this, tableIndex] {
        cancelChanges(tableIndex);
    });

    connect(refreshButton, &QPushButton::clicked, this, [this, tableIndex] {
        if (!m_modelsReady) return;
        auto *model = m_models[tableIndex];
        if (model->isDirty() && QMessageBox::question(this, "Обновление",
                "Отменить несохранённые изменения и перечитать таблицу?") != QMessageBox::Yes) return;
        if (auto *rel = qobject_cast<QSqlRelationalTableModel *>(model)) {
            for (int col = 0; col < rel->columnCount(); ++col) {
                if (auto *lookup = rel->relationModel(col)) lookup->select();
            }
        }
        model->revertAll();
        if (!model->select()) QMessageBox::warning(this, "Ошибка", model->lastError().text());
        else setStatus("Таблица обновлена.");
    });
    return page;
}

void Window::setupModels() {
    if (m_modelsReady) return;

    auto makeModel = [this](const QString &table, const QStringList &headers,
                            bool relational = false) -> QSqlTableModel * {
        QSqlTableModel *model = relational
            ? static_cast<QSqlTableModel *>(new QSqlRelationalTableModel(this, m_db.connection()))
            : new QSqlTableModel(this, m_db.connection());
        model->setTable(table);
        model->setEditStrategy(QSqlTableModel::OnManualSubmit);
        connect(model, &QSqlTableModel::primeInsert, this, [](int, QSqlRecord &record) {
            record.setGenerated(0, false);
        });
        for (int i = 0; i < headers.size(); ++i)
            model->setHeaderData(i, Qt::Horizontal, headers[i]);
        m_models.append(model);
        return model;
    };

    makeModel("manufacturers", {"ID", "Производитель"});
    makeModel("categories", {"ID", "Категория"});
    auto *equipment = static_cast<QSqlRelationalTableModel *>(makeModel("equipment",
        {"ID", "Название", "Производитель", "Категория", "Цена за день, руб.", "Количество"}, true));
    equipment->setRelation(2, QSqlRelation("manufacturers", "id", "name"));
    equipment->setRelation(3, QSqlRelation("categories", "id", "name"));
    makeModel("customers", {"ID", "Клиент", "Телефон"});
    auto *rentals = static_cast<QSqlRelationalTableModel *>(makeModel("rentals",
        {"ID", "Инвентарь", "Клиент", "Дата выдачи", "Вернуть до", "Дата возврата"}, true));
    rentals->setRelation(1, QSqlRelation("equipment", "id", "name"));
    rentals->setRelation(2, QSqlRelation("customers", "id", "name"));

    for (auto *model : m_models) {
        if (!model->select()) {
            QString error = model->lastError().text();
            for (auto *item : m_models) delete item;
            m_models.clear();
            setStatus("Ошибка загрузки таблиц: " + error);
            QMessageBox::critical(this, "Ошибка чтения таблицы", error);
            return;
        }
    }

    for (int i = 0; i < m_models.size(); ++i) {
        m_views[i]->setModel(m_models[i]);
        m_views[i]->hideColumn(0);
        if (i == Equipment || i == Rentals)
            m_views[i]->setItemDelegate(new QSqlRelationalDelegate(m_views[i]));
        m_views[i]->resizeColumnsToContents();
    }
    m_modelsReady = true;
}

void Window::addRecord(int tableIndex) {
    if (!m_modelsReady || tableIndex < 0 || tableIndex >= m_models.size()) {
        return;
    }

    QSqlTableModel *model = m_models[tableIndex];
    int row = model->rowCount();

    if (!model->insertRow(row)) {
        QMessageBox::warning(this, "Добавление записи", model->lastError().text());
        return;
    }

    if (tableIndex == Equipment) {
        model->setData(model->index(row, 4), 300);
        model->setData(model->index(row, 5), 1);
    } else if (tableIndex == Rentals) {
        model->setData(model->index(row, 3), QDate::currentDate());
        model->setData(model->index(row, 4), QDate::currentDate().addDays(3));
    }

    m_views[tableIndex]->scrollTo(model->index(row, 1));
    m_views[tableIndex]->selectRow(row);
    m_views[tableIndex]->edit(model->index(row, 1));
    setStatus("Добавлена новая строка. Заполните поля и нажмите «Сохранить изменения».");
}

void Window::deleteRecord(int tableIndex) {
    if (!m_modelsReady || tableIndex < 0 || tableIndex >= m_models.size()) {
        return;
    }

    QModelIndexList selected = m_views[tableIndex]->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        QMessageBox::information(this, "Удаление записи", "Сначала выберите строку таблицы.");
        return;
    }

    int row = selected.first().row();
    if (QMessageBox::question(this, "Удаление записи",
                              "Удалить выбранную запись? Изменение вступит в силу после сохранения.")
        != QMessageBox::Yes) {
        return;
    }

    if (!m_models[tableIndex]->removeRow(row)) {
        QMessageBox::warning(this, "Удаление записи", m_models[tableIndex]->lastError().text());
        return;
    }
    setStatus("Строка помечена на удаление. Нажмите «Сохранить изменения».");
}

void Window::saveChanges(int tableIndex) {
    if (!m_modelsReady || tableIndex < 0 || tableIndex >= m_models.size()) {
        return;
    }

    QSqlTableModel *model = m_models[tableIndex];
    auto connection = m_db.connection();
    if (!connection.transaction()) {
        QMessageBox::critical(this, "Ошибка транзакции", connection.lastError().text());
        return;
    }
    bool submitted = model->submitAll();
    bool committed = submitted && connection.commit();
    if (!committed) {
        QString error = submitted ? connection.lastError().text() : model->lastError().text();
        connection.rollback();
        model->revertAll();
        model->select();
        QMessageBox::critical(this, "Ошибка сохранения", error +
            "\nИзменения этой таблицы отменены. Исправьте данные и повторите ввод.");
        setStatus("Сохранение не выполнено.");
        return;
    }

    for (int i = 0; i < m_models.size(); ++i) {
        auto *other = m_models[i];
        if (other->isDirty()) continue;
        if (auto *rel = qobject_cast<QSqlRelationalTableModel *>(other)) {
            for (int col = 0; col < rel->columnCount(); ++col) {
                if (auto *lookup = rel->relationModel(col)) lookup->select();
            }
        }
        if (!other->select()) {
            setStatus("Изменения сохранены, но не удалось обновить таблицу: " + other->lastError().text());
            return;
        }
        m_views[i]->resizeColumnsToContents();
    }
    setStatus("Изменения в таблице сохранены в PostgreSQL.");
}

void Window::cancelChanges(int tableIndex) {
    if (!m_modelsReady || tableIndex < 0 || tableIndex >= m_models.size()) {
        return;
    }

    m_models[tableIndex]->revertAll();
    m_models[tableIndex]->select();
    setStatus("Несохранённые изменения отменены.");
}

