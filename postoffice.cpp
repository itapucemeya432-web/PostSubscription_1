#include "postoffice.h"
#include <algorithm>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

bool PostOffice::addPublication(std::unique_ptr<Publication> pub)
{
    if (!pub || findPublication(pub->code()))
        return false;
    m_publications.push_back(std::move(pub));
    return true;
}

bool PostOffice::removePublication(const QString &code)
{
    auto it = std::find_if(m_publications.begin(), m_publications.end(),
                           [&](const auto &p) { return p->code() == code; });
    if (it == m_publications.end())
        return false;
    m_publications.erase(it);
    return true;
}

const Publication *PostOffice::findPublication(const QString &code) const
{
    for (const auto &p : m_publications)
        if (p->code() == code)
            return p.get();
    return nullptr;
}

int PostOffice::addSubscriber(const QString &fullName, const QString &address)
{
    int id = m_nextSubscriberId++;
    m_subscribers.emplace_back(id, fullName, address);
    return id;
}

bool PostOffice::removeSubscriber(int id)
{
    auto it = std::find_if(m_subscribers.begin(), m_subscribers.end(),
                           [&](const Subscriber &s) { return s.id() == id; });
    if (it == m_subscribers.end())
        return false;
    m_subscribers.erase(it);
    return true;
}

const Subscriber *PostOffice::findSubscriber(int id) const
{
    for (const auto &s : m_subscribers)
        if (s.id() == id)
            return &s;
    return nullptr;
}

int PostOffice::addSubscription(int subscriberId, const QString &pubCode,
                                const QDate &start, int months)
{
    if (!findSubscriber(subscriberId) || !findPublication(pubCode) || months <= 0
        || hasOverlap(subscriberId, pubCode, start, months))
        return -1;
    int id = m_nextSubscriptionId++;
    m_subscriptions.emplace_back(id, subscriberId, pubCode, start, months);
    return id;
}

bool PostOffice::hasOverlap(int subscriberId, const QString &pubCode,
                            const QDate &start, int months) const
{
    for (const auto &s : m_subscriptions)
        if (s.subscriberId() == subscriberId && s.publicationCode() == pubCode
            && s.overlaps(start, months))
            return true;
    return false;
}

bool PostOffice::cancelSubscription(int id)
{
    auto it = std::find_if(m_subscriptions.begin(), m_subscriptions.end(),
                           [&](const Subscription &s) { return s.id() == id; });
    if (it == m_subscriptions.end())
        return false;
    m_subscriptions.erase(it);
    return true;
}

bool PostOffice::extendSubscription(int id, int extraMonths)
{
    if (extraMonths <= 0)
        return false;
    for (auto &s : m_subscriptions) {
        if (s.id() != id)
            continue;
        for (const auto &o : m_subscriptions)
            if (o.id() != id && o.subscriberId() == s.subscriberId()
                && o.publicationCode() == s.publicationCode()
                && o.overlaps(s.startDate(), s.months() + extraMonths))
                return false;
        s.extend(extraMonths);
        return true;
    }
    return false;
}

double PostOffice::subscriptionCost(const Subscription &s) const
{
    const Publication *p = findPublication(s.publicationCode());
    return p ? p->monthlyPrice() * s.months() : 0.0;
}

bool PostOffice::saveToFile(const QString &path) const
{
    QJsonArray pubs;
    for (const auto &p : m_publications) {
        QJsonObject o;
        o["code"] = p->code();
        o["title"] = p->title();
        o["basePrice"] = p->basePrice();
        o["type"] = p->typeName();
        pubs.append(o);
    }

    QJsonArray subs;
    for (const auto &s : m_subscribers) {
        QJsonObject o;
        o["id"] = s.id();
        o["fullName"] = s.fullName();
        o["address"] = s.address();
        subs.append(o);
    }

    QJsonArray items;
    for (const auto &s : m_subscriptions) {
        QJsonObject o;
        o["id"] = s.id();
        o["subscriberId"] = s.subscriberId();
        o["publicationCode"] = s.publicationCode();
        o["startDate"] = s.startDate().toString(Qt::ISODate);
        o["months"] = s.months();
        items.append(o);
    }

    QJsonObject root;
    root["publications"] = pubs;
    root["subscribers"] = subs;
    root["subscriptions"] = items;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(QJsonDocument(root).toJson());
    return true;
}

bool PostOffice::loadFromFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject())
        return false;
    QJsonObject root = doc.object();

    m_publications.clear();
    m_subscribers.clear();
    m_subscriptions.clear();
    m_nextSubscriberId = 1;
    m_nextSubscriptionId = 1;

    for (const auto &v : root["publications"].toArray()) {
        QJsonObject o = v.toObject();
        QString code = o["code"].toString();
        QString title = o["title"].toString();
        double price = o["basePrice"].toDouble();
        if (o["type"].toString() == "Журнал")
            m_publications.push_back(std::make_unique<Magazine>(code, title, price));
        else
            m_publications.push_back(std::make_unique<Newspaper>(code, title, price));
    }

    for (const auto &v : root["subscribers"].toArray()) {
        QJsonObject o = v.toObject();
        int id = o["id"].toInt();
        m_subscribers.emplace_back(id, o["fullName"].toString(), o["address"].toString());
        m_nextSubscriberId = std::max(m_nextSubscriberId, id + 1);
    }

    for (const auto &v : root["subscriptions"].toArray()) {
        QJsonObject o = v.toObject();
        int id = o["id"].toInt();
        m_subscriptions.emplace_back(id, o["subscriberId"].toInt(),
                                     o["publicationCode"].toString(),
                                     QDate::fromString(o["startDate"].toString(), Qt::ISODate),
                                     o["months"].toInt());
        m_nextSubscriptionId = std::max(m_nextSubscriptionId, id + 1);
    }
    return true;
}