#include "publication.h"

Publication::Publication(const QString &code, const QString &title, double basePrice)
    : m_code(code), m_title(title), m_basePrice(basePrice)
{
}