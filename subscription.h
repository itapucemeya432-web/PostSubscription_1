#pragma once
#include <QDate>
#include <QString>

class Subscription
{
public:
    enum class Status { NotStarted, Active, Expired };

    Subscription(int id, int subscriberId, const QString &publicationCode,
                 const QDate &startDate, int months);

    int id() const { return m_id; }
    int subscriberId() const { return m_subscriberId; }
    QString publicationCode() const { return m_publicationCode; }
    QDate startDate() const { return m_startDate; }
    int months() const { return m_months; }
    QDate endDate() const { return m_startDate.addMonths(m_months); }

    bool overlaps(const QDate &start, int months) const
    {
        return start < endDate() && m_startDate < start.addMonths(months);
    }

    Status status(const QDate &today = QDate::currentDate()) const
    {
        if (today < m_startDate)
            return Status::NotStarted;
        if (today >= endDate())
            return Status::Expired;
        return Status::Active;
    }

    int daysLeft(const QDate &today = QDate::currentDate()) const
    {
        return int(today.daysTo(endDate()));
    }

    static QString statusText(Status s)
    {
        switch (s) {
        case Status::NotStarted:
            return QStringLiteral("Не началась");
        case Status::Active:
            return QStringLiteral("Действует");
        case Status::Expired:
            return QStringLiteral("Истекла");
        }
        return QString();
    }

    void extend(int extraMonths);

private:
    int m_id;
    int m_subscriberId;
    QString m_publicationCode;
    QDate m_startDate;
    int m_months;
};
