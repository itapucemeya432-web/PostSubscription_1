#include "subscription.h"

Subscription::Subscription(int id, int subscriberId, const QString &publicationCode,
                           const QDate &startDate, int months)
    : m_id(id), m_subscriberId(subscriberId), m_publicationCode(publicationCode),
    m_startDate(startDate), m_months(months)
{
}

void Subscription::extend(int extraMonths)
{
    if (extraMonths > 0)
        m_months += extraMonths;
}