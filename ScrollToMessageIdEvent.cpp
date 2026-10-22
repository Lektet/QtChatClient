#include "ScrollToMessageIdEvent.h"

template<>
QEvent::Type CustomEvent<ScrollToMessageId>::eventType = QEvent::None;

ScrollToMessageIdEvent::ScrollToMessageIdEvent(const QString &msgId):
    CustomEvent(),
    id(msgId)
{

}

QString ScrollToMessageIdEvent::getId() const
{
    return id;
}
