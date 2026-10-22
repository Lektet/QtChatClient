#ifndef MESSAGESVIEWER_H
#define MESSAGESVIEWER_H

#include <QScrollArea>

#include <QVBoxLayout>

#include <QAbstractItemModel>
#include <QAbstractListModel>
#include <QLabel>

#include <list>

class MessagesViewer : public QScrollArea
{
    Q_OBJECT
public:
    explicit MessagesViewer(QWidget *parent = nullptr);

    void setModel(const QAbstractListModel *modelToSet);

    QPersistentModelIndex lastViewedMessagePersistentModelIndex() const;
    QPersistentModelIndex firstViewedMessagePersistentModelIndex() const;

    std::vector<QString> viewedIds() const;
    std::vector<int> viewedIndexes() const;

    virtual bool event(QEvent *e) override;

signals:
    void messagesIdsAbouttoBeViewed(const quint64 fromId, const quint64 toId);
    void resized();
    void viewedMessagesChanged();

private:
    const QAbstractListModel* model;

    QWidget* mainWidget;
    QVBoxLayout* mainWidgetLayout;

    std::list<QWidget*> messageWidgets;
    std::vector<QWidget*> viewedMessages;

    bool newMessagesAreAddedAfterCurrent;
    int oldScrollPos;
    int oldScrollMaximum;
    int scrollToIndex;

    bool scrollToBottom;

    void fillFromModel();
    void onRowsInserted(const QModelIndex &parent, int first, int last);
    void onRowsRemoved(const QModelIndex &parent, int first, int last);
    void onDataChanged(const QModelIndex &topLeft, const QModelIndex &bottomRight, const QVector<int> &roles = QVector<int>());

    void onScrollbarValueChanged(int value);
    void onScrollbarRangeChanged(int min, int max);

    // void scrollToBottom();

    QWidget* createMessageWidget(const QModelIndex& modelIndex);
};

#endif // MESSAGESVIEWER_H
