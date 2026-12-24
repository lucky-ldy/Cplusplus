#pragma once
#include<vector>
#include<utility>
#include<iostream>

// ------------------------------------------------------------
// 哈希表（开放定址法 + 线性探测）的简化版，思路类似 unordered_map
// 核心问题：两个不同的 key 算出的位置可能相同（哈希冲突）
// 解决办法：位置被占了就按 +1、+2、+3... 往后找空位（线性探测）
// ------------------------------------------------------------

// 每个槽位的三种状态：
// EXIST  : 这里存着有效数据
// EMPTY  : 从来没放过数据。查找时碰到它，说明后面不可能有目标，可以停止
// DELETE : 数据被删掉后留下的“墓碑”。查找时要跳过它继续往后找，
//          不能把它当 EMPTY，否则会把探测链截断，导致后面的元素找不到

//-----------------------------开放定址法------------------------------
namespace open_addressing
{   
    enum State
    {
        EXIST,
        EMPTY,
        DELETE
    };

    // 哈希表里一个槽位（桶）保存的内容：键值对 + 当前状态
    template<class K, class V>
    struct HashData
    {
        std::pair<K, V> _kv;
        State _state = EMPTY;   // 默认状态为空
    };

    template<class K, class V>
    class HashTable
    {
    public:
        // 构造函数：给桶数组一个初始大小（比如 10）
        // 不初始化的话 size() 为 0，第一次插入时 % 0 会直接崩溃
        HashTable(size_t n)
            :_table(n)
            , _n(0)
            {

            }

        // 插入一个键值对
        // 返回 true：插入成功；返回 false：key 已存在，不允许重复
        bool Insert(const std::pair<K, V>& kv)
        {
            // ===== 第 1 步：检查负载因子，太满就扩容（rehash）=====
            // 负载因子 = 有效元素个数 / 桶的个数
            // 超过 0.7 说明表太满，冲突会变多、查找变慢，需要扩容
            if ((double)_n / _table.size() >= 0.7)
            {
                // 新建一个临时哈希表，桶数组直接扩大到原来的 2 倍
                HashTable<K, V> newTable(_table.size() * 2);

                // 把旧表中的有效元素逐个重新插入到新表
                // 注意：不能直接拷贝位置！因为哈希是 key % 表大小，
                //       表大小变了，每个 key 的新位置都要重新计算
                for (size_t i = 0; i < _table.size(); ++i)
                {
                    if (_table[i]._state == EXIST)
                    {
                        newTable.Insert(_table[i]._kv);
                    }
                }

                // 新表换给当前对象，旧表跟着 newTable 析构自动释放
                _table.swap(newTable._table);
            }

            // ===== 第 2 步：探测找到该放的位置（顺便检查 key 是否重复）=====
            // hash0 是 key 的理想位置：直接对桶的个数取模
            size_t hash0 = kv.first % _table.size();
            size_t hashi = hash0;   // 当前探测到的位置
            size_t i = 1;           // 第几次探测

            // 只要当前位置有有效数据（EXIST），就说明被占了：
            //   - key 相同 -> 已经存在，插入失败，返回 false
            //   - key 不同 -> 冲突，往后挪一步继续找
            // 遇到 EMPTY 或 DELETE 时循环结束，该位置就可以放新数据
            while (_table[hashi]._state == EXIST)
            {
                if (_table[hashi]._kv.first == kv.first)
                {
                    return false;   // 去重：相同的 key 不重复插入
                }

                // 三种探测方式，用哪种就留哪种，其余注释掉；Find 要同步改

                // 线性探测
                // hashi = (hash0 + i) % _table.size();

                // 二次探测
                // size_t k = (i + 1) / 2, offset = (k * k) % _table.size();
                // hashi = (i % 2 == 1) ? (hash0 + _table.size() - offset) % _table.size() : (hash0 + offset) % _table.size();

                // 双散列
                size_t hash2 = kv.first % (_table.size() - 1) + 1;
                hashi = (hash0 + i * hash2) % _table.size();

                ++i;
            }

            // ===== 第 3 步：把数据放进找到的位置 =====
            _table[hashi]._kv = kv;
            _table[hashi]._state = EXIST;
            _n++;                   // 有效元素个数 +1

            return true;
        }

        // 查找 key：
        // 找到   -> 返回该槽位的指针（这样 Erase 可以直接改它的状态）
        // 找不到 -> 返回 nullptr
        HashData<K, V>* Find(const K& key)
        {
            size_t hash0 = key % _table.size();
            size_t hashi = hash0;
            size_t i = 1;

            // 注意循环条件是 state != EMPTY：
            // 遇到 DELETE（墓碑）要继续往后找，只有真正的 EMPTY 才说明不存在
            while (_table[hashi]._state != EMPTY)
            {
                // 当前位置有有效数据且 key 相同 -> 找到了
                if (_table[hashi]._state == EXIST && _table[hashi]._kv.first == key)
                {
                    return &_table[hashi];
                }

                // 探测方式和 Insert 保持一致，用哪种就留哪种，其余注释掉

                // 线性探测
                // hashi = (hash0 + i) % _table.size();

                // 二次探测
                // size_t k = (i + 1) / 2, offset = (k * k) % _table.size();
                // hashi = (i % 2 == 1) ? (hash0 + _table.size() - offset) % _table.size() : (hash0 + offset) % _table.size();

                // 双散列
                size_t hash2 = key % (_table.size() - 1) + 1;
                hashi = (hash0 + i * hash2) % _table.size();

                ++i;
            }

            // 碰到 EMPTY：说明这个 key 不存在
            return nullptr;
        }

        // 删除 key
        bool Erase(const K& key)
        {
            // 先查找，找不到就无法删除
            auto* ret = Find(key);
            if (ret == nullptr)
            {
                return false;
            }

            // 伪删除：不真正清除数据，只把状态改成 DELETE（墓碑）
            // 原因：如果直接改回 EMPTY，就会截断线性探测链，后面的元素会查不到
            ret->_state = DELETE;
            _n--;                   // 有效元素个数 -1
            return true;
        }

        // 打印整个哈希表，方便观察每个槽位的位置和状态
        void Print() const
        {
            std::cout << "table size: " << _table.size()
                    << ", count: " << _n << std::endl;
            for (size_t i = 0; i < _table.size(); ++i)
            {
                std::cout << "[" << i << "] ";
                if (_table[i]._state == EXIST)
                {
                    std::cout << "EXIST   " << _table[i]._kv.first
                            << " -> " << _table[i]._kv.second;
                }
                else if (_table[i]._state == DELETE)
                {
                    std::cout << "DELETE  (tombstone)";
                }
                else
                {
                    std::cout << "EMPTY";
                }
                std::cout << std::endl;
            }
        }

    private:
        std::vector<HashData<K, V>> _table; // 桶数组（哈希表本体）
        size_t _n = 0;                      //数（状态为数（状态为 EXIST 的个数）
    }; 
}

//-----------------------------链地址法------------------------------
namespace link_addressing
{
    // 链表节点：存键值对 + 指向同一个桶里的下一个节点
    template<class K, class V>
    struct HashNode
    {
        std::pair<K, V> _kv;
        HashNode<K, V>* _next;
        HashNode(const std::pair<K, V>& kv)
            :_kv(kv)
            , _next(nullptr)
        {

        }
    };

    template<class K, class V>
    class HashTable
    {
        typedef HashNode<K, V> Node;
    public:
        HashTable(size_t size)
            :_tables(size)
            , _n(0)
        {

        }

        bool Insert(const std::pair<K, V>& kv)
        {
            // 负载因子控制到 1，满了就扩容
            if (_n == _tables.size())
            {
                // 新建两倍大的表，把旧节点重新计算位置挂到新表
                // （直接复用旧节点，不用 new 新的，也不会泄漏旧节点）
                HashTable<K, V> newTable(_tables.size() * 2);

                for (size_t i = 0; i < _tables.size(); ++i)
                {
                    Node* cur = _tables[i];
                    while (cur)
                    {
                        Node* next = cur->_next;   // 先保存旧链的下一个节点
                        size_t hashi = cur->_kv.first % newTable._tables.size();
                        cur->_next = newTable._tables[hashi]; // 头插到新表对应桶
                        newTable._tables[hashi] = cur;
                        ++newTable._n;
                        cur = next;
                    }
                }

                // 新桶数组换给当前对象，旧桶数组随 newTable 析构释放
                _tables.swap(newTable._tables);
            }

            size_t hashi = kv.first % _tables.size();

            // 先检查该桶的链表里 key 是否已存在
            Node* cur = _tables[hashi];
            while (cur)
            {
                if (cur->_kv.first == kv.first)
                {
                    return false;   // 去重
                }
                cur = cur->_next;
            }

            // 头插法：新节点挂到该桶链表的最前面
            Node* newnode = new Node(kv);
            newnode->_next = _tables[hashi];
            _tables[hashi] = newnode;
            ++_n;
            return true;
        }

        // 打印每个桶里的链表
        void Print() const
        {
            std::cout << "table size: " << _tables.size()
                    << ", count: " << _n << std::endl;
            for (size_t i = 0; i < _tables.size(); ++i)
            {
                std::cout << "[" << i << "] ";
                Node* cur = _tables[i];
                while (cur)
                {
                    std::cout << cur->_kv.first << " -> " << cur->_kv.second << " ";
                    cur = cur->_next;
                }
                std::cout << std::endl;
            }
        }

    private:
        std::vector<Node*> _tables;   // 桶数组，每个桶挂一条单链表
        size_t _n;                    // 有效元素个数
    };
}
