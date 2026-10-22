#include "MessageModel.h"

#include <QJsonObject>

#include "MessageDataRole.h"

#include <QDebug>

const QString MESSAGE_USERNAME_KEY = "Username";
const QString MESSAGE_TEXT_KEY = "Text";
const QString MESSAGE_ID_KEY = "Id";
const QString MESSAGE_POST_TIME_KEY = "Time";

MessagesModel::MessagesModel(QObject *parent) :
    QAbstractListModel{parent},
    minId(-1),
    maxId(-1)
{

}

int MessagesModel::rowCount(const QModelIndex &parent) const
{
    return messages.size();
}

QVariant MessagesModel::data(const QModelIndex &index, int role) const
{
    if(!index.isValid()){
        qWarning() << "Invalid model index";
        return QVariant();
    }

    if(index.row() >= messages.size()){
        qWarning() << "Incorrect model index";
    }

    switch (role) {
        case MessageDataRole::Id:{
            return messages.at(index.row()).id;
            break;
        }
        case MessageDataRole::Username:{
            return messages.at(index.row()).username;
            break;
        }
        case MessageDataRole::Text:{
            return messages.at(index.row()).text;
            break;
        }
        case MessageDataRole::Time:{
            bool convertIsOk = false;
            auto msecs = messages.at(index.row()).postTime.toLongLong(&convertIsOk);
            if(!convertIsOk){
                qDebug() << "Error converting QString value to quint64";
                return QVariant();
            }
            return QDateTime::fromMSecsSinceEpoch(msecs);
            break;
        }
        default:
            return QVariant();
    }
}

//TODO: Make only required changes in messagesToSet
void MessagesModel::setMessages(const std::vector<ChatMessageData> messagesToSet)
{
    beginResetModel();
    for(auto& message: messagesToSet){
        auto it = messages.insert(messages.cend(), message);
        messageIteratorById[message.id] = it;
    }

    endResetModel();
}

void MessagesModel::addMessages(std::vector<ChatMessageData> messagesToAdd)
{
    if(messagesToAdd.empty()){
        return;
    }

    qulonglong id = 0;
    for(auto& msg: messagesToAdd){
        auto nextId = msg.id.toULongLong();
        if(nextId < id){
            return;
        }
        id = nextId;
    }

    if(messages.empty()){
        minId = messagesToAdd.front().id.toULongLong();
        maxId = messagesToAdd.back().id.toULongLong();
        beginInsertRows(QModelIndex(), 0, messagesToAdd.size() - 1);
        messages.insert(messages.begin(), messagesToAdd.begin(), messagesToAdd.end());
        endInsertRows();
        return;
    }

    auto lastMessageToAddId = messagesToAdd.back().id.toULongLong();
    if(lastMessageToAddId > maxId){
        maxId = lastMessageToAddId;
        int insertPos = messages.size();
        qDebug() << "messages.size(): " << messages.size();
        std::vector<ChatMessageData> messagesToAppend;
        auto messagesIt = messages.end() - 1;
        for(auto it = messagesToAdd.rbegin(); it != messagesToAdd.rend(); ++it){
            if(it->id == messagesIt->id){
                if(messagesToAppend.size() > 0){
                    beginInsertRows(QModelIndex(), insertPos, insertPos + messagesToAppend.size() - 1);
                    messages.insert(messagesIt + 1, messagesToAppend.begin(), messagesToAppend.end());
                    endInsertRows();
                    messagesToAppend.clear();
                    messagesIt = std::find_if(messages.begin(), messages.end(), [it](const ChatMessageData& data){
                        return data.id == it->id;
                    });
                }
                if(messagesIt == messages.begin()){
                    insertPos = 0;
                    continue;
                }
                --messagesIt;
                --insertPos;
            }
            else{
                messagesToAppend.push_back(*it);
            }
        }
        if(messagesToAppend.size() != 0){
            beginInsertRows(QModelIndex(), insertPos, insertPos + messagesToAppend.size() - 1);
            messages.insert(messagesIt + 1, messagesToAppend.begin(), messagesToAppend.end());
            endInsertRows();
        }
    }

    auto firstMessageToAddId = messagesToAdd.front().id.toULongLong();
    if(firstMessageToAddId < minId){
        minId = firstMessageToAddId;
        insertMessagesAsc(messages.begin(), 0, messagesToAdd);
    }

    int insertPos = 0;
    MessagesDeque::iterator messagesIt;
    for(auto it = messages.begin(); it != messages.end(); ++it){
        if(it->id.toULongLong() >= firstMessageToAddId){
            return;
        }
        messagesIt = it;
        ++insertPos;
    }
    insertMessagesAsc(messagesIt, insertPos, messagesToAdd);
}

void MessagesModel::removeMessages(const int from, int count)
{
    if(from < 0 || from >= rowCount()){
        qWarning() << "Invalid from argument value";
        return;
    }
    if(count < 0){
        qWarning() << "Invalid count argument value";
        return;
    }
    if((from + count) > rowCount()){
        qWarning() << "Invalid arguments";
        return;
    }

    beginRemoveRows(QModelIndex(), from, from + count - 1);

    if(from == 0){
        for(int i = 0; i < count; ++i){
            messages.pop_back();
        }
        minId = messages.back().id.toULongLong();
    }
    else if(rowCount() == (from + count)){
        for(int i = 0; i < count; ++i){
            messages.pop_front();
        }
        maxId = messages.front().id.toULongLong();
    }
    else{
        messages.erase(messages.begin() + from, messages.begin() + from + count - 1);
    }

    endRemoveRows();
}

quint64 MessagesModel::findIdIndex(const QString &element)
{
    auto it = std::find_if(messages.begin(), messages.end(), [&element](const ChatMessageData& data){
        return data.id == element;
    });
    return std::distance(messages.begin(), it);
}

void MessagesModel::insertMessagesAsc(MessagesDeque::iterator messagesIt, qulonglong insertPos, std::vector<ChatMessageData> newMessages)
{
    std::vector<ChatMessageData> messagesToAppend;
    for(auto it = newMessages.begin(); it != newMessages.end(); ++it){
        if(it->id == messagesIt->id){
            if(messagesToAppend.size() > 0){
                beginInsertRows(QModelIndex(), insertPos, insertPos + messagesToAppend.size() - 1);
                messages.insert(messagesIt, messagesToAppend.begin(), messagesToAppend.end());
                endInsertRows();
                messagesToAppend.clear();
                messagesIt = std::find_if(messages.begin(), messages.end(), [it](const ChatMessageData& data){
                    return data.id == it->id;
                });
            }
            if(messagesIt == messages.end()){
                insertPos = messages.size();
                continue;
            }
            ++messagesIt;
            ++insertPos;
        }
        else{
            messagesToAppend.push_back(*it);
        }
    }
    if(messagesToAppend.size() != 0){
        beginInsertRows(QModelIndex(), insertPos, insertPos + messagesToAppend.size() - 1);
        messages.insert(messagesIt, messagesToAppend.begin(), messagesToAppend.end());
        endInsertRows();
    }
}
