#ifndef CUSTOMEVENT_H
#define CUSTOMEVENT_H

#include <QEvent>

enum EventNames { ScrollToMessageId };

template<EventNames E>
class CustomEvent : public QEvent
{
public:
    CustomEvent() : QEvent(registeredType())
    {
    }

    static QEvent::Type eventType;

private:
    static QEvent::Type registeredType();
};

template<EventNames E>
QEvent::Type CustomEvent<E>::registeredType()
{
    if (eventType == QEvent::None)
    {
        int generatedType = QEvent::registerEventType();
        eventType = static_cast<QEvent::Type>(generatedType);
    }
    return eventType;
}

#endif // CUSTOMEVENT_H
