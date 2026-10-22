#ifndef SCROLLTOMESSAGEIDEVENT_H
#define SCROLLTOMESSAGEIDEVENT_H

#include "CustomEvent.h"

class ScrollToMessageIdEvent: public CustomEvent<EventNames::ScrollToMessageId>{
public:
    ScrollToMessageIdEvent(const QString& msgId);

    QString getId() const;

private:
    QString id;
};


#endif // SCROLLTOMESSAGEIDEVENT_H
