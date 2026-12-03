#include "mainwindow.h"
#include "effects.h"
#include "macui.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

namespace {

QTableWidgetItem *setCell(QTableWidget *t, int r, int c, const QString &text,
                          Qt::Alignment a = Qt::AlignLeft | Qt::AlignVCenter)
{
    auto *it = new QTableWidgetItem(text);
    it->setTextAlignment(a);
    t->setItem(r, c, it);
    return it;
}

void styleTable(QTableWidget *t)
{
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setAlternatingRowColors(true);
    t->setShowGrid(false);
    t->verticalHeader()->hide();
    t->verticalHeader()->setDefaultSectionSize(40);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->horizontalHeader()->setHighlightSections(false);
}

QVariant selectedKey(QTableWidget *t)
{
    const auto rows = t->selectionModel()->selectedRows();
    if (rows.isEmpty())
        return {};
    auto *it = t->item(rows.first().row(), 0);
    return it ? it->data(Qt::UserRole) : QVariant();
}

QColor statusColor(Subscription::Status s)
{
    switch (s) {
    case Subscription::Status::Active: return QColor("#8fd3f4");
    case Subscription::Status::NotStarted: return QColor("#d5d9df");
    case Subscription::Status::Expired: return QColor("#e0587d");
    }
    return QColor("#f3eef0");
}

QString money(double v) { return QString::number(v, 'f', 2) + QStringLiteral(" ₽"); }

} // namespace

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("Почтовые подписки"));
    setWindowIcon(Mac::appIcon());
    resize(1200, 760);
    setMinimumSize(1000, 640);

    m_filePath = QCoreApplication::applicationDirPath() + "/data.json";
    if (QFile::exists(m_filePath))
        m_office.loadFromFile(m_filePath);

    auto *root = new QWidget;
    auto *rootLay = new QHBoxLayout(root);
    rootLay->setContentsMargins(0, 0, 0, 0);
    rootLay->setSpacing(0);

    auto *sidebar = new QWidget;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(230);
    auto *sLay = new QVBoxLayout(sidebar);
    sLay->setContentsMargins(0, 0, 0, 0);
    sLay->setSpacing(0);
    auto *appTitle = new QLabel(QStringLiteral("Почта"));
    appTitle->setObjectName("appTitle");
    m_nav = new QListWidget;
    m_nav->setObjectName("nav");
    m_nav->addItems({QStringLiteral("Сводка"), QStringLiteral("Издания"),
                     QStringLiteral("Подписчики"), QStringLiteral("Подписки")});
    m_nav->setFocusPolicy(Qt::NoFocus);
    sLay->addWidget(appTitle);
    sLay->addWidget(m_nav, 1);

    m_stack = new FadeStack;
    m_stack->addWidget(buildDashboard());

    auto *addPub = makeButton(QStringLiteral("Добавить"), true);
    auto *delPub = makeButton(QStringLiteral("Удалить"), false, true);
    connect(addPub, &QPushButton::clicked, this, &MainWindow::addPublication);
    connect(delPub, &QPushButton::clicked, this, &MainWindow::removePublication);
    m_stack->addWidget(buildListPage(QStringLiteral("Издания"),
                                     {QStringLiteral("Код"), QStringLiteral("Название"), QStringLiteral("Тип"), QStringLiteral("Цена в месяц")},
                                     m_pubView, {addPub, delPub}));

    auto *addSub = makeButton(QStringLiteral("Добавить"), true);
    auto *delSub = makeButton(QStringLiteral("Удалить"), false, true);
    connect(addSub, &QPushButton::clicked, this, &MainWindow::addSubscriber);
    connect(delSub, &QPushButton::clicked, this, &MainWindow::removeSubscriber);
    m_stack->addWidget(buildListPage(QStringLiteral("Подписчики"),
                                     {QStringLiteral("№"), QStringLiteral("ФИО"), QStringLiteral("Адрес"), QStringLiteral("Активных подписок")},
                                     m_subscriberView, {addSub, delSub}));

    auto *addSn = makeButton(QStringLiteral("Оформить"), true);
    auto *extSn = makeButton(QStringLiteral("Продлить"));
    auto *delSn = makeButton(QStringLiteral("Отменить"), false, true);
    connect(addSn, &QPushButton::clicked, this, &MainWindow::addSubscription);
    connect(extSn, &QPushButton::clicked, this, &MainWindow::extendSubscription);
    connect(delSn, &QPushButton::clicked, this, &MainWindow::cancelSubscription);
    m_statusFilter = new QComboBox;
    m_statusFilter->addItems({QStringLiteral("Все статусы"), QStringLiteral("Действует"),
                              QStringLiteral("Не началась"), QStringLiteral("Истекла")});
    m_statusFilter->setFixedWidth(170);
    connect(m_statusFilter, &QComboBox::currentIndexChanged, this, [this] { applyFilters(); });
    m_stack->addWidget(buildListPage(QStringLiteral("Подписки"),
                                     {QStringLiteral("№"), QStringLiteral("Подписчик"), QStringLiteral("Издание"), QStringLiteral("Начало"),
                                      QStringLiteral("Окончание"), QStringLiteral("Срок"), QStringLiteral("Стоимость"), QStringLiteral("Статус")},
                                     m_subscriptionView, {addSn, extSn, delSn}, m_statusFilter));

    rootLay->addWidget(sidebar);
    rootLay->addWidget(m_stack, 1);
    setCentralWidget(root);

    connect(m_nav, &QListWidget::currentRowChanged, this, [this](int row) {
        m_stack->slideTo(row);
        if (row == 0)
            refreshDashboard();
    });
    m_nav->setCurrentRow(0);

    refreshAll();

    auto *splash = new SplashOverlay(this);
    connect(splash, &SplashOverlay::finished, splash, &QObject::deleteLater);
    QTimer::singleShot(0, splash, [this, splash] {
        splash->setGeometry(rect());
        splash->show();
        splash->raise();
        splash->start();
    });
}

QPushButton *MainWindow::makeButton(const QString &text, bool primary, bool danger)
{
    auto *b = new QPushButton(text);
    b->setCursor(Qt::PointingHandCursor);
    if (primary)
        b->setProperty("primary", true);
    if (danger)
        b->setProperty("danger", true);
    ButtonFx::install(b);
    return b;
}

QWidget *MainWindow::buildDashboard()
{
    auto *page = new QWidget;
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(28, 24, 28, 24);
    lay->setSpacing(16);

    auto *title = new QLabel(QStringLiteral("Сводка"));
    title->setObjectName("pageTitle");
    lay->addWidget(title);

    auto *cards = new QHBoxLayout;
    cards->setSpacing(16);
    m_cardPubs = new StatCard(QStringLiteral("Издания"), QString(), 0);
    m_cardSubscribers = new StatCard(QStringLiteral("Подписчики"), QString(), 0);
    m_cardActive = new StatCard(QStringLiteral("Активные подписки"), QString(), 0);
    m_cardRevenue = new StatCard(QStringLiteral("Выручка в месяц"), QStringLiteral(" ₽"), 2);
    cards->addWidget(m_cardPubs);
    cards->addWidget(m_cardSubscribers);
    cards->addWidget(m_cardActive);
    cards->addWidget(m_cardRevenue);
    lay->addLayout(cards);

    auto *bottom = new QHBoxLayout;
    bottom->setSpacing(18);

    auto *left = new QVBoxLayout;
    auto *l1 = new QLabel(QStringLiteral("Статусы подписок"));
    l1->setObjectName("sectionTitle");
    auto *chartCard = new QFrame;
    chartCard->setObjectName("card");
    auto *cl = new QVBoxLayout(chartCard);
    cl->setContentsMargins(12, 12, 12, 12);
    m_donut = new DonutChart;
    cl->addWidget(m_donut);
    Mac::shadow(chartCard);
    left->addWidget(l1);
    left->addWidget(chartCard, 1);

    auto *right = new QVBoxLayout;
    auto *l2 = new QLabel(QStringLiteral("Заканчиваются в ближайшие 30 дней"));
    l2->setObjectName("sectionTitle");
    m_expiringTable = new QTableWidget(0, 4);
    m_expiringTable->setHorizontalHeaderLabels({QStringLiteral("Подписчик"), QStringLiteral("Издание"),
                                                QStringLiteral("Окончание"), QStringLiteral("Осталось")});
    styleTable(m_expiringTable);
    m_expiringEmpty = new EmptyState;
    m_expiringEmpty->setTexts(QStringLiteral("Всё спокойно"),
                              QStringLiteral("В ближайшие 30 дней подписки не заканчиваются"));
    m_expiringBody = new QStackedWidget;
    m_expiringBody->addWidget(m_expiringTable);
    m_expiringBody->addWidget(m_expiringEmpty);
    right->addWidget(l2);
    right->addWidget(m_expiringBody, 1);

    bottom->addLayout(left, 5);
    bottom->addLayout(right, 6);
    lay->addLayout(bottom, 1);
    return page;
}

QWidget *MainWindow::buildListPage(const QString &title, const QStringList &headers, ListView &v,
                                   const QList<QPushButton *> &buttons, QWidget *extra)
{
    auto *page = new QWidget;
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(28, 24, 28, 24);
    lay->setSpacing(14);

    auto *head = new QHBoxLayout;
    auto *t = new QLabel(title);
    t->setObjectName("pageTitle");
    v.search = new QLineEdit;
    v.search->setPlaceholderText(QStringLiteral("Поиск"));
    v.search->setClearButtonEnabled(true);
    v.search->setFixedWidth(260);
    head->addWidget(t);
    head->addStretch();
    head->addWidget(v.search);
    lay->addLayout(head);

    auto *bar = new QHBoxLayout;
    bar->setSpacing(8);
    for (auto *b : buttons)
        bar->addWidget(b);
    bar->addStretch();
    if (extra)
        bar->addWidget(extra);
    lay->addLayout(bar);

    v.table = new QTableWidget(0, headers.size());
    v.table->setHorizontalHeaderLabels(headers);
    styleTable(v.table);
    v.empty = new EmptyState;
    v.body = new QStackedWidget;
    v.body->addWidget(v.table);
    v.body->addWidget(v.empty);
    lay->addWidget(v.body, 1);

    connect(v.search, &QLineEdit::textChanged, this, [this] { applyFilters(); });
    return page;
}

void MainWindow::fillPublications()
{
    auto *t = m_pubView.table;
    const auto &pubs = m_office.publications();
    t->setRowCount(int(pubs.size()));
    int r = 0;
    for (const auto &p : pubs) {
        setCell(t, r, 0, p->code())->setData(Qt::UserRole, p->code());
        setCell(t, r, 1, p->title());
        setCell(t, r, 2, p->typeName());
        setCell(t, r, 3, money(p->monthlyPrice()), Qt::AlignRight | Qt::AlignVCenter);
        ++r;
    }
}

void MainWindow::fillSubscribers()
{
    auto *t = m_subscriberView.table;
    const auto &subs = m_office.subscribers();
    t->setRowCount(int(subs.size()));
    int r = 0;
    for (const auto &s : subs) {
        int active = 0;
        for (const auto &sn : m_office.subscriptions())
            if (sn.subscriberId() == s.id() && sn.status() == Subscription::Status::Active)
                ++active;
        setCell(t, r, 0, QString::number(s.id()))->setData(Qt::UserRole, s.id());
        setCell(t, r, 1, s.fullName());
        setCell(t, r, 2, s.address());
        setCell(t, r, 3, QString::number(active), Qt::AlignRight | Qt::AlignVCenter);
        ++r;
    }
}

void MainWindow::fillSubscriptions()
{
    auto *t = m_subscriptionView.table;
    const auto &list = m_office.subscriptions();
    t->setRowCount(int(list.size()));
    int r = 0;
    for (const auto &s : list) {
        const Subscriber *sub = m_office.findSubscriber(s.subscriberId());
        const Publication *pub = m_office.findPublication(s.publicationCode());
        setCell(t, r, 0, QString::number(s.id()))->setData(Qt::UserRole, s.id());
        setCell(t, r, 1, sub ? sub->fullName() : QStringLiteral("—"));
        setCell(t, r, 2, pub ? pub->title() : s.publicationCode());
        setCell(t, r, 3, s.startDate().toString("dd.MM.yyyy"));
        setCell(t, r, 4, s.endDate().toString("dd.MM.yyyy"));
        setCell(t, r, 5, QStringLiteral("%1 мес.").arg(s.months()));
        setCell(t, r, 6, money(m_office.subscriptionCost(s)), Qt::AlignRight | Qt::AlignVCenter);
        auto *st = setCell(t, r, 7, Subscription::statusText(s.status()));
        st->setForeground(statusColor(s.status()));
        QFont f = st->font();
        f.setBold(true);
        st->setFont(f);
        ++r;
    }
}

void MainWindow::refreshDashboard()
{
    m_cardPubs->setNumber(double(m_office.publications().size()));
    m_cardSubscribers->setNumber(double(m_office.subscribers().size()));
    m_cardActive->setNumber(m_office.countByStatus(Subscription::Status::Active));
    m_cardRevenue->setNumber(m_office.monthlyRevenue());
    m_donut->setValues(m_office.countByStatus(Subscription::Status::Active),
                       m_office.countByStatus(Subscription::Status::NotStarted),
                       m_office.countByStatus(Subscription::Status::Expired));

    const auto soon = m_office.expiringSoon(30);
    m_expiringTable->setRowCount(int(soon.size()));
    int r = 0;
    for (const Subscription *s : soon) {
        const Subscriber *sub = m_office.findSubscriber(s->subscriberId());
        const Publication *pub = m_office.findPublication(s->publicationCode());
        setCell(m_expiringTable, r, 0, sub ? sub->fullName() : QStringLiteral("—"));
        setCell(m_expiringTable, r, 1, pub ? pub->title() : s->publicationCode());
        setCell(m_expiringTable, r, 2, s->endDate().toString("dd.MM.yyyy"));
        auto *d = setCell(m_expiringTable, r, 3, QStringLiteral("%1 дн.").arg(s->daysLeft()));
        d->setForeground(s->daysLeft() <= 7 ? QColor("#ff6b8a") : QColor("#f2c9d3"));
        ++r;
    }
    m_expiringBody->setCurrentIndex(soon.empty() ? 1 : 0);
}

void MainWindow::refreshAll()
{
    fillPublications();
    fillSubscribers();
    fillSubscriptions();
    refreshDashboard();
    applyFilters();
}

void MainWindow::filterView(ListView &v, const QString &emptyTitle, const QString &emptySub,
                            int statusCol, const QString &status)
{
    const QString q = v.search->text().trimmed();
    int visible = 0;
    for (int r = 0; r < v.table->rowCount(); ++r) {
        bool match = q.isEmpty();
        for (int c = 0; c < v.table->columnCount() && !match; ++c) {
            auto *it = v.table->item(r, c);
            if (it && it->text().contains(q, Qt::CaseInsensitive))
                match = true;
        }
        if (match && statusCol >= 0 && !status.isEmpty()) {
            auto *it = v.table->item(r, statusCol);
            match = it && it->text() == status;
        }
        v.table->setRowHidden(r, !match);
        if (match)
            ++visible;
    }
    if (visible > 0) {
        v.body->setCurrentIndex(0);
    } else {
        if (v.table->rowCount() == 0)
            v.empty->setTexts(emptyTitle, emptySub);
        else
            v.empty->setTexts(QStringLiteral("Ничего не найдено"),
                              QStringLiteral("Измените запрос или фильтр"));
        v.body->setCurrentIndex(1);
    }
}

void MainWindow::applyFilters()
{
    if (!m_statusFilter)
        return;
    filterView(m_pubView, QStringLiteral("Пока нет изданий"),
               QStringLiteral("Нажмите «Добавить», чтобы создать первое"), -1, QString());
    filterView(m_subscriberView, QStringLiteral("Пока нет подписчиков"),
               QStringLiteral("Нажмите «Добавить», чтобы создать первого"), -1, QString());
    const QString st = m_statusFilter->currentIndex() > 0 ? m_statusFilter->currentText() : QString();
    filterView(m_subscriptionView, QStringLiteral("Пока нет подписок"),
               QStringLiteral("Нажмите «Оформить», чтобы создать первую"), 7, st);
}

void MainWindow::commit(const QString &message)
{
    m_office.saveToFile(m_filePath);
    refreshAll();
    Mac::toast(this, message);
}

void MainWindow::addPublication()
{
    Sheet dlg(this, QStringLiteral("Новое издание"), QStringLiteral("Добавить"));
    auto *type = new QComboBox;
    type->addItems({QStringLiteral("Газета"), QStringLiteral("Журнал")});
    auto *code = new QLineEdit;
    auto *title = new QLineEdit;
    auto *price = new QDoubleSpinBox;
    price->setRange(0.01, 100000.0);
    price->setDecimals(2);
    price->setSuffix(QStringLiteral(" ₽"));
    price->setValue(100.0);
    price->setButtonSymbols(QAbstractSpinBox::NoButtons);
    dlg.form()->addRow(QStringLiteral("Тип"), type);
    dlg.form()->addRow(QStringLiteral("Код"), code);
    dlg.form()->addRow(QStringLiteral("Название"), title);
    dlg.form()->addRow(QStringLiteral("Базовая цена"), price);
    dlg.setValidator([&]() -> QString {
        if (code->text().trimmed().isEmpty())
            return QStringLiteral("Укажите код издания");
        if (title->text().trimmed().isEmpty())
            return QStringLiteral("Укажите название");
        if (m_office.findPublication(code->text().trimmed()))
            return QStringLiteral("Издание с таким кодом уже существует");
        return QString();
    });
    if (dlg.exec() != QDialog::Accepted)
        return;
    const QString c = code->text().trimmed();
    const QString t = title->text().trimmed();
    if (type->currentIndex() == 0)
        m_office.addPublication(std::make_unique<Newspaper>(c, t, price->value()));
    else
        m_office.addPublication(std::make_unique<Magazine>(c, t, price->value()));
    commit(QStringLiteral("Издание добавлено"));
}

void MainWindow::removePublication()
{
    const QVariant key = selectedKey(m_pubView.table);
    if (!key.isValid()) {
        Mac::toast(this, QStringLiteral("Сначала выберите издание"));
        return;
    }
    const QString code = key.toString();
    for (const auto &s : m_office.subscriptions())
        if (s.publicationCode() == code) {
            QMessageBox::warning(this, QStringLiteral("Удаление"),
                                 QStringLiteral("На это издание есть подписки. Сначала отмените их."));
            return;
        }
    if (QMessageBox::question(this, QStringLiteral("Удаление"),
                              QStringLiteral("Удалить издание «%1»?").arg(code)) != QMessageBox::Yes)
        return;
    m_office.removePublication(code);
    commit(QStringLiteral("Издание удалено"));
}

void MainWindow::addSubscriber()
{
    Sheet dlg(this, QStringLiteral("Новый подписчик"), QStringLiteral("Добавить"));
    auto *name = new QLineEdit;
    auto *address = new QLineEdit;
    dlg.form()->addRow(QStringLiteral("ФИО"), name);
    dlg.form()->addRow(QStringLiteral("Адрес"), address);
    dlg.setValidator([&]() -> QString {
        if (name->text().trimmed().isEmpty())
            return QStringLiteral("Укажите ФИО");
        if (address->text().trimmed().isEmpty())
            return QStringLiteral("Укажите адрес");
        return QString();
    });
    if (dlg.exec() != QDialog::Accepted)
        return;
    m_office.addSubscriber(name->text().trimmed(), address->text().trimmed());
    commit(QStringLiteral("Подписчик добавлен"));
}

void MainWindow::removeSubscriber()
{
    const QVariant key = selectedKey(m_subscriberView.table);
    if (!key.isValid()) {
        Mac::toast(this, QStringLiteral("Сначала выберите подписчика"));
        return;
    }
    const int id = key.toInt();
    for (const auto &s : m_office.subscriptions())
        if (s.subscriberId() == id) {
            QMessageBox::warning(this, QStringLiteral("Удаление"),
                                 QStringLiteral("У подписчика есть подписки. Сначала отмените их."));
            return;
        }
    if (QMessageBox::question(this, QStringLiteral("Удаление"),
                              QStringLiteral("Удалить подписчика №%1?").arg(id)) != QMessageBox::Yes)
        return;
    m_office.removeSubscriber(id);
    commit(QStringLiteral("Подписчик удалён"));
}

void MainWindow::addSubscription()
{
    if (m_office.subscribers().empty()) {
        Mac::toast(this, QStringLiteral("Сначала добавьте подписчика"));
        return;
    }
    if (m_office.publications().empty()) {
        Mac::toast(this, QStringLiteral("Сначала добавьте издание"));
        return;
    }
    Sheet dlg(this, QStringLiteral("Новая подписка"), QStringLiteral("Оформить"));
    auto *sub = new QComboBox;
    for (const auto &s : m_office.subscribers())
        sub->addItem(QStringLiteral("%1 (№%2)").arg(s.fullName()).arg(s.id()), s.id());
    auto *pub = new QComboBox;
    for (const auto &p : m_office.publications())
        pub->addItem(QStringLiteral("%1 — %2").arg(p->code(), p->title()), p->code());
    auto *date = new QDateEdit(QDate::currentDate());
    date->setCalendarPopup(true);
    date->setDisplayFormat("dd.MM.yyyy");
    auto *months = new QSpinBox;
    months->setRange(1, 36);
    months->setValue(3);
    months->setSuffix(QStringLiteral(" мес."));
    months->setButtonSymbols(QAbstractSpinBox::NoButtons);
    dlg.form()->addRow(QStringLiteral("Подписчик"), sub);
    dlg.form()->addRow(QStringLiteral("Издание"), pub);
    dlg.form()->addRow(QStringLiteral("Начало"), date);
    dlg.form()->addRow(QStringLiteral("Срок"), months);
    dlg.setValidator([&]() -> QString {
        if (m_office.hasOverlap(sub->currentData().toInt(), pub->currentData().toString(),
                                date->date(), months->value()))
            return QStringLiteral("У подписчика уже есть пересекающаяся подписка на это издание");
        return QString();
    });
    if (dlg.exec() != QDialog::Accepted)
        return;
    m_office.addSubscription(sub->currentData().toInt(), pub->currentData().toString(),
                             date->date(), months->value());
    commit(QStringLiteral("Подписка оформлена"));
}

void MainWindow::cancelSubscription()
{
    const QVariant key = selectedKey(m_subscriptionView.table);
    if (!key.isValid()) {
        Mac::toast(this, QStringLiteral("Сначала выберите подписку"));
        return;
    }
    if (QMessageBox::question(this, QStringLiteral("Отмена подписки"),
                              QStringLiteral("Отменить подписку №%1?").arg(key.toInt())) != QMessageBox::Yes)
        return;
    m_office.cancelSubscription(key.toInt());
    commit(QStringLiteral("Подписка отменена"));
}

void MainWindow::extendSubscription()
{
    const QVariant key = selectedKey(m_subscriptionView.table);
    if (!key.isValid()) {
        Mac::toast(this, QStringLiteral("Сначала выберите подписку"));
        return;
    }
    Sheet dlg(this, QStringLiteral("Продление подписки"), QStringLiteral("Продлить"));
    auto *months = new QSpinBox;
    months->setRange(1, 36);
    months->setValue(1);
    months->setSuffix(QStringLiteral(" мес."));
    months->setButtonSymbols(QAbstractSpinBox::NoButtons);
    dlg.form()->addRow(QStringLiteral("На сколько"), months);
    if (dlg.exec() != QDialog::Accepted)
        return;
    if (!m_office.extendSubscription(key.toInt(), months->value())) {
        Mac::toast(this, QStringLiteral("Продление пересекается с другой подпиской"));
        return;
    }
    commit(QStringLiteral("Подписка продлена"));
}

void MainWindow::saveData()
{
    if (m_office.saveToFile(m_filePath))
        Mac::toast(this, QStringLiteral("Данные сохранены"));
    else
        Mac::toast(this, QStringLiteral("Не удалось сохранить"));
}

void MainWindow::loadData()
{
    if (m_office.loadFromFile(m_filePath)) {
        refreshAll();
        Mac::toast(this, QStringLiteral("Данные загружены"));
    } else {
        Mac::toast(this, QStringLiteral("Не удалось загрузить"));
    }
}