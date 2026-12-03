#pragma once
#include <QMainWindow>
#include "postoffice.h"

class QListWidget;
class QTableWidget;
class QLineEdit;
class QComboBox;
class QStackedWidget;
class QPushButton;
class FadeStack;
class StatCard;
class DonutChart;
class EmptyState;

struct ListView
{
    QTableWidget *table = nullptr;
    QLineEdit *search = nullptr;
    QStackedWidget *body = nullptr;
    EmptyState *empty = nullptr;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void addPublication();
    void removePublication();
    void addSubscriber();
    void removeSubscriber();
    void addSubscription();
    void cancelSubscription();
    void extendSubscription();
    void saveData();
    void loadData();

private:
    QWidget *buildDashboard();
    QWidget *buildListPage(const QString &title, const QStringList &headers, ListView &view,
                           const QList<QPushButton *> &buttons, QWidget *extra = nullptr);
    void fillPublications();
    void fillSubscribers();
    void fillSubscriptions();
    void refreshDashboard();
    void refreshAll();
    void applyFilters();
    void filterView(ListView &v, const QString &emptyTitle, const QString &emptySub,
                    int statusCol, const QString &status);
    void commit(const QString &message);
    QPushButton *makeButton(const QString &text, bool primary = false, bool danger = false);

    PostOffice m_office;
    QString m_filePath;

    QListWidget *m_nav = nullptr;
    FadeStack *m_stack = nullptr;

    StatCard *m_cardPubs = nullptr;
    StatCard *m_cardSubscribers = nullptr;
    StatCard *m_cardActive = nullptr;
    StatCard *m_cardRevenue = nullptr;
    DonutChart *m_donut = nullptr;
    QTableWidget *m_expiringTable = nullptr;
    QStackedWidget *m_expiringBody = nullptr;
    EmptyState *m_expiringEmpty = nullptr;

    ListView m_pubView;
    ListView m_subscriberView;
    ListView m_subscriptionView;
    QComboBox *m_statusFilter = nullptr;
};