#pragma once
#include <algorithm>
#include <memory>
#include <vector>
#include <QDate>
#include <QString>
#include "publication.h"
#include "subscriber.h"
#include "subscription.h"

class PostOffice
{
public:
    void addPublication(std::unique_ptr<Publication> pub);
    bool removePublication(const QString &code);
    const Publication *findPublication(const QString &code) const;

    int addSubscriber(const QString &fullName, const QString &address);
    bool removeSubscriber(int id);
    const Subscriber *findSubscriber(int id) const;

    int addSubscription(int subscriberId, const QString &pubCode, const QDate &start, int months);
    bool hasOverlap(int subscriberId, const QString &pubCode, const QDate &start, int months) const;
    bool cancelSubscription(int id);
    bool extendSubscription(int id, int extraMonths);
    double subscriptionCost(const Subscription &s) const;

    bool saveToFile(const QString &path) const;
    bool loadFromFile(const QString &path);

    int countByStatus(Subscription::Status status, const QDate &today = QDate::currentDate()) const
    {
        int n = 0;
        for (const auto &s : m_subscriptions)
            if (s.status(today) == status)
                ++n;
        return n;
    }

    double monthlyRevenue(const QDate &today = QDate::currentDate()) const
    {
        double sum = 0.0;
        for (const auto &s : m_subscriptions) {
            if (s.status(today) != Subscription::Status::Active)
                continue;
            if (const Publication *p = findPublication(s.publicationCode()))
                sum += p->monthlyPrice();
        }
        return sum;
    }

    std::vector<const Subscription *> expiringSoon(int days, const QDate &today = QDate::currentDate()) const
    {
        std::vector<const Subscription *> out;
        for (const auto &s : m_subscriptions)
            if (s.status(today) == Subscription::Status::Active && s.daysLeft(today) <= days)
                out.push_back(&s);
        std::sort(out.begin(), out.end(), [](const Subscription *a, const Subscription *b) {
            return a->endDate() < b->endDate();
        });
        return out;
    }

    const std::vector<std::unique_ptr<Publication>> &publications() const { return m_publications; }
    const std::vector<Subscriber> &subscribers() const { return m_subscribers; }
    const std::vector<Subscription> &subscriptions() const { return m_subscriptions; }

private:
    std::vector<std::unique_ptr<Publication>> m_publications;
    std::vector<Subscriber> m_subscribers;
    std::vector<Subscription> m_subscriptions;
    int m_nextSubscriberId = 1;
    int m_nextSubscriptionId = 1;
};
