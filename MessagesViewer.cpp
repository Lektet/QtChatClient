#include "MessagesViewer.h"

#include <MessageDataRole.h>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QDateTime>
#include <QScrollBar>

#include <QSettings>

#include <QEvent>

#include "ScrollToMessageIdEvent.h"

#include <QDebug>

const QString dateTimeFormat = "dd.MM.yyyy hh:mm:ss";

MessagesViewer::MessagesViewer(QWidget *parent)
    : QScrollArea{parent},
    model(nullptr),
    mainWidget(new QWidget(this)),
    mainWidgetLayout(new QVBoxLayout(mainWidget)),
    newMessagesAreAddedAfterCurrent(false),
    oldScrollPos(0),
    oldScrollMaximum(0),
    scrollToBottom(true),
    scrollToIndex(-1)
{
    setWidgetResizable(true);
    setWidget(mainWidget);

    mainWidget->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);

    connect(verticalScrollBar(), &QScrollBar::valueChanged,
            this, &MessagesViewer::onScrollbarValueChanged);
    connect(verticalScrollBar(), &QScrollBar::rangeChanged,
            this, &MessagesViewer::onScrollbarRangeChanged);
}

void MessagesViewer::setModel(const QAbstractListModel * modelToSet)
{
    if(model != nullptr){
        disconnect(model, &QAbstractListModel::modelReset, this, &MessagesViewer::fillFromModel);
        disconnect(model, &QAbstractListModel::rowsInserted, this, &MessagesViewer::onRowsInserted);
        disconnect(model, &QAbstractListModel::rowsRemoved, this, &MessagesViewer::onRowsRemoved);
        disconnect(model, &QAbstractListModel::dataChanged, this, &MessagesViewer::onDataChanged);
        disconnect(model, &QAbstractListModel::layoutChanged, this, &MessagesViewer::fillFromModel);
    }

    model = modelToSet;

    connect(model, &QAbstractListModel::modelReset, this, &MessagesViewer::fillFromModel);
    connect(model, &QAbstractListModel::rowsInserted, this, &MessagesViewer::onRowsInserted);
    connect(model, &QAbstractListModel::rowsRemoved, this, &MessagesViewer::onRowsRemoved);
    connect(model, &QAbstractListModel::dataChanged, this, &MessagesViewer::onDataChanged);
    connect(model, &QAbstractListModel::layoutChanged, this, &MessagesViewer::fillFromModel);

    fillFromModel();
}

QPersistentModelIndex MessagesViewer::lastViewedMessagePersistentModelIndex() const
{
    return viewedMessages.back()->property("modelIndex").toPersistentModelIndex();
}

QPersistentModelIndex MessagesViewer::firstViewedMessagePersistentModelIndex() const
{
    return viewedMessages.front()->property("modelIndex").toPersistentModelIndex();
}

std::vector<QString> MessagesViewer::viewedIds() const
{
    std::vector<QString> ids;
    for(const auto widget: viewedMessages){
        ids.push_back(widget->property("id").toString());
    }
    return ids;
}

std::vector<int> MessagesViewer::viewedIndexes() const
{
    std::vector<int> ids;
    for(const auto widget: viewedMessages){
        auto modelIndex = widget->property("modelIndex").toPersistentModelIndex();
        if(modelIndex.isValid()){
            ids.push_back(widget->property("modelIndex").toPersistentModelIndex().row());
        }
    }
    return ids;
}

bool MessagesViewer::event(QEvent *e)
{
    if(e->type() == ScrollToMessageIdEvent::eventType){
        auto scrollToEvent = static_cast<ScrollToMessageIdEvent*>(e);
        auto idToScrollTo = scrollToEvent->getId();
        for(auto widget: messageWidgets){
            if(widget->property("id").toString() == idToScrollTo){
                ensureWidgetVisible(widget);
                break;
            }
        }
        return true;
    }

    return QScrollArea::event(e);
}

void MessagesViewer::fillFromModel()
{
    for(auto& widget: messageWidgets){
        widget->deleteLater();
    }
    messageWidgets.clear();

    for (int i = 0; i < model->rowCount() ; ++i) {
        auto modelIndex = model->index(i, 0);        
        auto messageWidget = createMessageWidget(modelIndex);

        messageWidgets.push_back(messageWidget);
        mainWidgetLayout->addWidget(messageWidget);
    }
}

void MessagesViewer::onRowsInserted(const QModelIndex &parent, int first, int last)
{
    assert(first <= messageWidgets.size());

    scrollToIndex = -1;
    scrollToBottom = false;

    // auto oldScrollMaximum = mainWidget->height();
    if(!viewedMessages.empty()){
        auto lastViewedId = viewedMessages.back()->property("id").toString();
        auto lastLoadedId = messageWidgets.back()->property("id").toString();
        if(lastViewedId == lastLoadedId){
            scrollToBottom = true;
        }
        else{
            if(last == model->rowCount() - 1){
                QSettings settings;
                auto username = settings.value("username").toString();
                for(int i = first; i <= last; ++i){
                    if(model->index(i).data(MessageDataRole::Username).toString() == username){
                        scrollToIndex = i;
                    }
                }
            }
            if(scrollToIndex < 0){
                auto lastViewedMessageModelIndex = viewedMessages.back()->property("modelIndex").toPersistentModelIndex();
                newMessagesAreAddedAfterCurrent = first > lastViewedMessageModelIndex.row();
            }
        }
    }
    else{
        scrollToBottom = true;
    }

    std::list<QWidget*>::iterator itToInsert;
    if(last == model->rowCount() - 1){
        itToInsert = messageWidgets.end();
    }
    else{
        itToInsert = std::next(messageWidgets.begin(), first + 1);
    }

    qDebug() << "model.rowCount(): " << model->rowCount();
    for(auto i = last; i >= first; --i){
        auto newMessageWidget = createMessageWidget(model->index(i,0));
        itToInsert = messageWidgets.insert(itToInsert, newMessageWidget);
        mainWidgetLayout->insertWidget(first, newMessageWidget);

        qDebug() << "Inserted from model row: " << i
                 << ", with id: " << model->index(i).data(MessageDataRole::Id).toString()
                 << ", with text: " << model->index(i).data(MessageDataRole::Text).toString()
                 << ", at: " << first;
    }
}

void MessagesViewer::onRowsRemoved(const QModelIndex &parent, int first, int last)
{
    assert(last <= messageWidgets.size());

    auto itToDelete = std::next(messageWidgets.begin(), first);
    for(auto i = 0; i < last - first; ++i){
        (*itToDelete)->deleteLater();
        itToDelete = messageWidgets.erase(itToDelete);
    }
}

void MessagesViewer::onDataChanged(const QModelIndex &topLeft, const QModelIndex &bottomRight, const QVector<int> &roles)
{
    assert(topLeft.column() == 0 && bottomRight.column() == 0);
    assert(topLeft.isValid() && bottomRight.isValid());
    assert(bottomRight.row() <= messageWidgets.size());

    //TODO: Implement message widget
    // auto itToUpdate = std::next(messageWidgets.begin(), topLeft.row());
    // for(int i = 0; i <= bottomRight.row() - topLeft.row(); i++){
    //     auto widget = (*itToUpdate);this
    //     if(roles.contains(MessageDataRole::Id)){
    //         widget.
    //     }
    // }
}

void MessagesViewer::onScrollbarValueChanged(int value)
{
    oldScrollPos = value;

    std::vector<QWidget*> newViwedWidgets;
    bool viewedWidgetsChanged = false;
    auto oldViwedIt = viewedMessages.begin();
    for(const auto widget: messageWidgets){
        if(!widget->visibleRegion().isEmpty()){
            newViwedWidgets.push_back(widget);

            if(viewedMessages.empty()){
                viewedWidgetsChanged = true;
                continue;
            }

            if((*oldViwedIt) != widget){
                viewedWidgetsChanged = true;
            }
            oldViwedIt++;
        }
    }

    if(viewedWidgetsChanged){
        viewedMessages = newViwedWidgets;
        emit viewedMessagesChanged();
    }
}

void MessagesViewer::onScrollbarRangeChanged(int min, int max)
{
    if(scrollToBottom){
        verticalScrollBar()->setValue(max);
    }
    else if(scrollToIndex >= 0){
        ensureWidgetVisible(*std::next(messageWidgets.begin(), scrollToIndex));
    }
    else if(newMessagesAreAddedAfterCurrent){
        verticalScrollBar()->setValue(oldScrollPos);
    }
    else{
        verticalScrollBar()->setValue(verticalScrollBar()->value() + max - oldScrollMaximum);
    }
    oldScrollMaximum = max;
}

QWidget* MessagesViewer::createMessageWidget(const QModelIndex &modelIndex)
{
    auto messageWidget = new QWidget();
    messageWidget->setObjectName("messageWidget");
    messageWidget->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    messageWidget->setStyleSheet("QWidget#messageWidget{"
                                 "background-color: #E0E0E0;"
                                 "border: 1px solid #AAAAAA;"
                                 "border-radius: 5px;"
                                 "}");
    auto messageLayout = new QVBoxLayout();
    messageWidget->setLayout(messageLayout);
    auto messageHeaderLayout = new QHBoxLayout();

    auto usernameLabel = new QLabel(modelIndex.data(MessageDataRole::Username).toString());
    auto messageDateTime = new QLabel(modelIndex.data(MessageDataRole::Time).toDateTime().toString(dateTimeFormat));
    messageHeaderLayout->addWidget(usernameLabel);
    messageHeaderLayout->addWidget(messageDateTime, 0, Qt::AlignRight);

    //        auto messageTextLabel = new MessageLabel(modelIndex.data(MessageDataRole::Text).toString());
    auto messageTextLabel = new QLabel(modelIndex.data(MessageDataRole::Text).toString());
    messageTextLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    messageTextLabel->setWordWrap(true);

    messageLayout->addLayout(messageHeaderLayout);
    messageLayout->addWidget(messageTextLabel);

    messageWidget->setProperty("id", modelIndex.data(MessageDataRole::Id));
    messageWidget->setProperty("modelIndex", QPersistentModelIndex(modelIndex));

    return messageWidget;
}
