#ifndef DATAMANAGER_H
#define DATAMANAGER_H

#include "messagestruct.h"
#include <QObject>
#include <QMap>

class DataManager : public QObject
{
    Q_OBJECT
public:
    static DataManager* instance();

    void clear();
    void removeByPath(const QString& path);

    void setDataItem(const QString& path, const DataItem& d);
    void setBytItem(const QString& path, const BytItem& d);
    void setBitItem(const QString& path, const BitItem& d);
    void setBitMsgItem(const QString& path, const BitMessageItem& d);

    bool getDataItem(const QString& path, DataItem& out);
    bool getBytItem(const QString& path, BytItem& out);
    bool getBitItem(const QString& path, BitItem& out);
    bool getBitMsgItem(const QString& path, BitMessageItem& out);

private:
    explicit DataManager(QObject *parent = nullptr);
    static DataManager* ins;

    QMap<QString, DataItem> m_dataMap;
    QMap<QString, BytItem> m_bytMap;
    QMap<QString, BitItem> m_bitMap;
    QMap<QString, BitMessageItem> m_msgMap;
};

#endif // DATAMANAGER_H
