#include "datamanager.h"

// 全局单例实例指针，确保整个程序只有一个数据管理器
DataManager* DataManager::ins = nullptr;

// 构造函数：私有，外部不能直接创建对象，只能通过 instance() 获取
DataManager::DataManager(QObject *parent) : QObject(parent) {}

/**
 * @brief 获取单例实例（全局唯一的数据管理器）
 * 保证整个程序中只有一个 DataManager，所有界面共用同一套数据
 */
DataManager* DataManager::instance() {
    if (!ins)
        ins = new DataManager;  // 第一次使用时创建
    return ins;
}

/**
 * @brief 清空所有存储的数据
 * 用于重置、重新加载数据时使用
 */
void DataManager::clear() {
    m_dataMap.clear();     // 清空所有 DataItem
    m_bytMap.clear();      // 清空所有 BytItem
    m_bitMap.clear();      // 清空所有 BitItem
    m_msgMap.clear();      // 清空所有 BitMessageItem
}

/**
 * @brief 根据节点路径删除对应的数据
 * @param path 节点路径（如 data/byt/code）
 */
void DataManager::removeByPath(const QString& path) {
    m_dataMap.remove(path);
    m_bytMap.remove(path);
    m_bitMap.remove(path);
    m_msgMap.remove(path);
}

// ==================== 存储数据接口 ====================
/**
 * @brief 保存 DataItem 结构体到指定路径
 * @param path 节点唯一路径（key）
 * @param d 要存储的结构体数据
 */
void DataManager::setDataItem(const QString& path, const DataItem& d) {
    m_dataMap[path] = d;
}

/**
 * @brief 保存 BytItem 结构体到指定路径
 */
void DataManager::setBytItem(const QString& path, const BytItem& d) {
    m_bytMap[path] = d;
}

/**
 * @brief 保存 BitItem 结构体到指定路径
 */
void DataManager::setBitItem(const QString& path, const BitItem& d) {
    m_bitMap[path] = d;
}

/**
 * @brief 保存 BitMessageItem 结构体到指定路径
 */
void DataManager::setBitMsgItem(const QString& path, const BitMessageItem& d) {
    m_msgMap[path] = d;
}

// ==================== 读取数据接口 ====================
/**
 * @brief 从指定路径读取 DataItem
 * @param path 节点路径
 * @param out 输出参数，读取到的数据会放在这里
 * @return true 读取成功 | false 路径不存在
 */
bool DataManager::getDataItem(const QString& path, DataItem& out) {
    if (!m_dataMap.contains(path))
        return false;

    out = m_dataMap[path];
    return true;
}

/**
 * @brief 从指定路径读取 BytItem
 */
bool DataManager::getBytItem(const QString& path, BytItem& out) {
    if (!m_bytMap.contains(path))
        return false;

    out = m_bytMap[path];
    return true;
}

/**
 * @brief 从指定路径读取 BitItem
 */
bool DataManager::getBitItem(const QString& path, BitItem& out) {
    if (!m_bitMap.contains(path))
        return false;

    out = m_bitMap[path];
    return true;
}

/**
 * @brief 从指定路径读取 BitMessageItem
 */
bool DataManager::getBitMsgItem(const QString& path, BitMessageItem& out) {
    if (!m_msgMap.contains(path))
        return false;

    out = m_msgMap[path];
    return true;
}
