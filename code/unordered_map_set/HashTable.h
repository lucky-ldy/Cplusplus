#pragma once
#include<vector>
#include<utility>
#include<iostream>
#include<string>

// ------------------------------------------------------------
// 哈希表的两种实现，思路类似 unordered_map：
//   1. open_addressing（开放定址法）：
//      元素直接放进桶数组，冲突时按某种步长在表里找下一个空位
//      支持线性探测 / 二次探测 / 双散列（当前启用的是双散列）
//   2. link_addressing（链地址法 / 拉链法）：
//      每个桶挂一条单链表，冲突的元素都挂到同一个桶的链表上
// 核心问题：不同的 key 算出的位置可能相同（哈希冲突）
// ------------------------------------------------------------

// 哈希函数仿函数：把 key 转成一个整数，用来算桶号
template<class K>
struct HashFunc
{
    size_t operator()(const K& key) const
    {
        return (size_t)key;   // 整数类型的 key 直接转成 size_t
    }
};

// 对 string 做特化：把字符逐个累加成一个整数哈希值
template<>
struct HashFunc<std::string>
{
    size_t operator()(const std::string& s) const
    {
        size_t hash = 0;
        for (char c : s)
        {
            hash = hash * 131 + c;   // 131 是常用的小质数底
        }
        return hash;
    }
};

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

    // 开放定址法哈希表：所有元素都直接存放在 _table 这个槽位数组里
    template<class K, class V>
    class HashTable
    {
    public:
        // 构造函数：给桶数组一个初始大小（比如 10）
        // 不初始化的话 size() 为 0，第一次插入时 % 0 会直接崩溃
        HashTable(size_t n)
            :_table(n)      // 桶数组开 n 个槽位，默认状态都是 EMPTY
            , _n(0)         // 还没有有效元素
            {

            }

        // 析构函数：槽位里的 HashData 是按值存在 vector 里的，
        // vector 析构时会自动释放，不需要手动 delete 任何东西
        ~HashTable()
        {
            // 桶数组是 vector，析构时会自动释放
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
                // 第二个哈希函数：h2(key) = key % (表大小 - 1) + 1
                // 取值范围 1 ~ 表大小-1，保证步长不为 0、不会原地打转
                // 第 i 次探测的位置 = (hash0 + i * hash2) % 表大小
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
            // 和 Insert 一样：先算理想位置，再按同一种探测方式往后找
            size_t hash0 = key % _table.size();
            size_t hashi = hash0;   // 当前探测到的位置
            size_t i = 1;           // 第几次探测

            // 注意循环条件是 state != EMPTY：
            //   - EXIST 且 key 相同 -> 找到了
            //   - DELETE（墓碑）-> 跳过，继续往后找
            //   - 只有碰到真正的 EMPTY 才说明这个 key 不存在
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
                // 这里的公式必须和 Insert 里的完全一样，只是 key 的变量名不同
                size_t hash2 = key % (_table.size() - 1) + 1;
                hashi = (hash0 + i * hash2) % _table.size();

                ++i;
            }

            // 碰到 EMPTY：说明这个 key 不存在
            return nullptr;
        }

        // 删除 key：
        // 找到 -> 标记成 DELETE 墓碑，有效元素个数 -1，返回 true
        // 找不到 -> 返回 false
        bool Erase(const K& key)
        {
            // 先查找，找不到就无法删除
            auto* ret = Find(key);
            if (ret == nullptr)
            {
                return false;
            }

            // 伪删除：不真正清除数据，只把状态改成 DELETE（墓碑）
            // 原因：如果直接改回 EMPTY，就会截断探测链，后面的元素会查不到
            ret->_state = DELETE;
            _n--;                   // 有效元素个数 -1
            return true;
        }

        // 打印整个哈希表，方便观察每个槽位的位置和状态
        // 输出格式：每行一个槽位 [下标] 状态  key -> value
        // EXIST 显示键值对，DELETE 显示墓碑，EMPTY 显示空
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
        std::vector<HashData<K, V>> _table; // 桶数组（哈希表本体），每个元素是一个槽位
        size_t _n = 0;                      // 有效元素个数（状态为 EXIST 的个数，DELETE 不算）
    }; 
}

//-----------------------------链地址法------------------------------
// 思路：桶数组里每个位置不放元素本身，而是放一条单链表的头指针
// 冲突的 key 都挂到同一个桶的链表上（拉链法）
//   插入：算桶号 -> 挂到链表头部（头插法）
//   查找：算桶号 -> 遍历该桶的链表比较 key
//   删除：在链表里找到节点，让前一个节点跳过它，再 delete
// 优点：不需要墓碑，删除简单，负载因子可以超过 1
//
// 泛化后的模板参数：
//   K         : key 的类型（Find / Erase 用它查找、去重）
//   V         : 表里真正存的数据类型
//               map 存 pair<K, T>，set 直接存 K
//   KeyofType : 仿函数，负责从 V 数据里取出 key
//   Hash      : 仿函数，负责把 key 转成整数哈希值，默认 HashFunc<K>
namespace link_addressing
{
    // 打印数据的小工具：普通类型直接输出，pair 输出 first -> second
    template<class T>
    void PrintData(const T& data)
    {
        std::cout << data;
    }

    template<class A, class B>
    void PrintData(const std::pair<A, B>& data)
    {
        std::cout << data.first << " -> " << data.second;
    }

    // 链表节点：存数据 + 指向同一个桶里的下一个节点
    template<class T>
    struct HashNode
    {
        T _data;                 // 存的数据（map 是 pair<K, V>，set 是 K）
        HashNode<T>* _next;      // 同一个桶里下一个节点的指针
        HashNode(const T& data)
            :_data(data)
            , _next(nullptr)     // 新节点默认接在链尾，next 为空
        {

        }
    };


    // 前向声明：迭代器里要用到 HashTable 类型，先声明一下
    template<class K, class T, class KeyofType, class Hash>
    class HashTable;

    // 哈希表迭代器：链地址法的迭代器要跨桶走链表
    // 它同时持有「当前节点指针」和「指向哈希表的指针」
    template<class T, class K, class KeyofType, class Hash = HashFunc<K>>
    struct HashTableiterator
    {
        typedef HashNode<T> Node;
        typedef HashTable<K, T, KeyofType, Hash> Table;   // 所遍历的哈希表类型
        typedef HashTableiterator<T, K, KeyofType, Hash> Self;          // 自身类型
        typedef const HashTableiterator<T, K, KeyofType, Hash> ConstSelf; // const 限定的自身类型

        Node* _node;   // 当前指向的节点
        Table* _ht;    // 当前遍历的哈希表

        HashTableiterator(Node* node, Table* ht)
        :_node(node)
        ,_ht(ht)
        {

        }

        // 前置 ++：先走到链表的下一个节点；
        // 如果链表走完了，就在哈希表里往后找下一个非空的桶
        Self& operator++()
        {
            if (_node->_next)
            {
                _node = _node->_next;
            }
            else
            {
                KeyofType koft;
                Hash hash;
                size_t hashi = hash(koft(_node->_data)) % _ht->_tables.size();
                ++hashi;   // 当前桶走完了，从下一个桶开始找
                while (hashi < _ht->_tables.size() && _ht->_tables[hashi] == nullptr)
                {
                    ++hashi;
                }

                if (hashi == _ht->_tables.size())
                {
                    _node = nullptr;   // 后面没桶了 -> 变成 end()
                }
                else
                {
                    _node = _ht->_tables[hashi];
                }
            }
            return *this;
        }

        // 后置 ++：it++ 用，返回自增前的自己
        Self operator++(int)
        {
            Self tmp(*this);
            ++(*this);
            return tmp;
        }

        // 解引用：返回节点里存的数据（map 是 pair，set 是 key）
        T& operator*() const
        {
            return _node->_data;
        }

        // 箭头：支持 it->first / it->second 这种访问
        T* operator->() const
        {
            return &_node->_data;
        }

        // 判断两个迭代器是否不相等（指向不同节点）
        bool operator!=(const Self& other) const
        {
            return _node != other._node;
        }

        // 判断两个迭代器是否相等（指向同一节点）
        bool operator==(const Self& other) const
        {
            return _node == other._node;
        }
    };

    // const 迭代器：只能读，不能通过它修改数据
    // 节点指针和哈希表指针都带 const，解引用返回 const T&
    template<class T, class K, class KeyofType, class Hash = HashFunc<K>>
    struct HashTableconst_iterator
    {
        typedef HashNode<T> Node;
        typedef HashTable<K, T, KeyofType, Hash> Table;   // 所遍历的哈希表类型
        typedef HashTableconst_iterator<T, K, KeyofType, Hash> Self;

        const Node* _node;   // 当前指向的节点（只读）
        const Table* _ht;    // 当前遍历的哈希表（只读）

        HashTableconst_iterator(const Node* node, const Table* ht)
        :_node(node)
        ,_ht(ht)
        {

        }

        // 前置 ++：和普通迭代器一样，先走链表下一个节点，走完找下一个非空桶
        Self& operator++()
        {
            if (_node->_next)
            {
                _node = _node->_next;
            }
            else
            {
                KeyofType koft;
                Hash hash;
                size_t hashi = hash(koft(_node->_data)) % _ht->_tables.size();
                ++hashi;   // 当前桶走完了，从下一个桶开始找
                while (hashi < _ht->_tables.size() && _ht->_tables[hashi] == nullptr)
                {
                    ++hashi;
                }

                if (hashi == _ht->_tables.size())
                {
                    _node = nullptr;   // 后面没桶了 -> 变成 const_end()
                }
                else
                {
                    _node = _ht->_tables[hashi];
                }
            }
            return *this;
        }

        // 后置 ++：it++ 用，返回自增前的自己
        Self operator++(int)
        {
            Self tmp(*this);
            ++(*this);
            return tmp;
        }

        // 解引用：只能读，返回 const 引用
        const T& operator*() const
        {
            return _node->_data;
        }

        // 箭头：支持 it->first / it->second 这种只读访问
        const T* operator->() const
        {
            return &_node->_data;
        }

        // 判断两个迭代器是否不相等（指向不同节点）
        bool operator!=(const Self& other) const
        {
            return _node != other._node;
        }

        // 判断两个迭代器是否相等（指向同一节点）
        bool operator==(const Self& other) const
        {
            return _node == other._node;
        }
    };

    // 链地址法哈希表：_tables 是一排桶，每个桶存一条单链表的头指针
    template<class K, class T, class KeyofType, class Hash = HashFunc<K>>
    class HashTable
    {
        typedef HashNode<T> Node;   // Node 就是链表节点，节点里存的是 T 类型数据
    public:

        // 迭代器类型：供 begin()/end() 及外层容器（unordered_map/set）使用
        typedef HashTableiterator<T, K, KeyofType, Hash> iterator;
        typedef HashTableconst_iterator<T, K, KeyofType, Hash> const_iterator;

        // 迭代器要访问私有的 _tables，声明成友元
        friend struct HashTableiterator<T, K, KeyofType, Hash>;
        friend struct HashTableconst_iterator<T, K, KeyofType, Hash>;

        // begin()：找到第一个非空桶，从它的链表头开始
        iterator begin()
        {
            // 从头开始找第一个非空的桶，从它的链表头开始遍历
            for (size_t i = 0; i < _tables.size(); ++i)
            {
                if (_tables[i] != nullptr)
                {
                    return iterator(_tables[i], this);
                }
            }
            return end();
        }

        // end()：用空节点 nullptr 表示「遍历结束」
        iterator end()
        {
            return iterator(nullptr, this);
        }

        // const_begin()：const 版本，找到第一个非空桶，返回只读迭代器
        const_iterator const_begin() const
        {
            for (size_t i = 0; i < _tables.size(); ++i)
            {
                if (_tables[i] != nullptr)
                {
                    return const_iterator(_tables[i], this);
                }
            }
            return const_end();
        }

        // const_end()：const 版本的末尾（空节点 nullptr）
        const_iterator const_end() const
        {
            return const_iterator(nullptr, this);
        }

        // 构造函数：桶的个数不传时默认开 10 个
        // （unordered_map / unordered_set 里默认构造 _ht 时要用到默认参数）
        HashTable(size_t size = 10)
            :_tables(size)   // 开 size 个桶，每个桶初始为空链表(nullptr)
            , _n(0)          // 还没有元素
        {

        }

        // 析构：一条条链表挨个 delete 所有节点，防止内存泄漏
        ~HashTable()
        {
           for (size_t i = 0; i < _tables.size(); ++i)
           {
               Node* cur = _tables[i];
               while (cur)
               {
                   Node* next = cur->_next;  // 先记住下一个节点，删掉 cur 后才找得到
                   delete cur;
                   cur = next;
               }
               _tables[i] = nullptr;
           }
        }

        // 插入数据 data：
        // 返回 std::pair<迭代器, bool>：
        //   bool 为 true  表示插入成功，迭代器指向新插入的节点
        //   bool 为 false 表示 key 已存在，迭代器指向已经存在的节点
        std::pair<iterator, bool> Insert(const T& data)
        {
            KeyofType koft;   // 从数据里取出 key 的仿函数对象
            Hash hash;        // 计算 key 哈希值的仿函数对象

            // 先用取出的 key 查一下是否已经存在，存在就不能重复插
            Node* existing = Find(koft(data));
            if(existing != nullptr)
            {
                return { iterator(existing, this), false };   // 去重，返回已存在的节点
            }

            // 负载因子控制到 1：元素个数 == 桶的个数时扩容
            // （链地址法一个桶可以挂多个节点，所以负载因子可以到 1）
            if (_n == _tables.size())
            {
                // 新建两倍大的表，把旧节点重新计算位置挂到新表
                // （直接复用旧节点，不用 new 新的，也不会泄漏旧节点）
                HashTable<K, T, KeyofType, Hash> newTable(_tables.size() * 2);

                // 遍历旧表的每一个桶（每条链表），把节点一个个搬到新表
                for (size_t i = 0; i < _tables.size(); ++i)
                {
                    Node* cur = _tables[i];
                    while (cur)
                    {
                        Node* next = cur->_next;   // 先保存旧链的下一个节点
                        // 桶变多了，节点要按新表大小重新算桶号
                        size_t hashi = hash(koft(cur->_data)) % newTable._tables.size();
                        cur->_next = newTable._tables[hashi]; // 头插到新表对应桶
                        newTable._tables[hashi] = cur;
                        ++newTable._n;
                        cur = next;
                    }
                }

                // 新桶数组换给当前对象，旧桶数组随 newTable 析构释放
                _tables.swap(newTable._tables);
            }

            // 算这个 key 应该在哪个桶
            size_t hashi = hash(koft(data)) % _tables.size();

            // 再检查该桶的链表里 key 是否已存在（去重）
            Node* cur = _tables[hashi];
            while (cur)
            {
                if (koft(cur->_data) == koft(data))
                {
                    return { iterator(cur, this), false };   // 去重，返回已存在的节点
                }
                cur = cur->_next;
            }

            // 头插法：新节点挂到该桶链表的最前面
            Node* newnode = new Node(data);
            newnode->_next = _tables[hashi];
            _tables[hashi] = newnode;
            ++_n;
            return { iterator(newnode, this), true };
        }

        // 查找 key：
        // 找到 -> 返回对应节点的指针；找不到 -> 返回 nullptr
        Node* Find(const K& key)
        {
            KeyofType koft;
            Hash hash;
            // 先算桶号，再顺着这个桶的链表往下找
            size_t hashi = hash(key) % _tables.size();
            Node* cur = _tables[hashi];
            while (cur)
            {
                if (koft(cur->_data) == key)
                {
                    return cur;   // 找到了
                }
                cur = cur->_next; // 继续往链表后面找
            }
            return nullptr;       // 整条链表找完了也没有
        }

        // 删除 key：
        // 找到 -> 在链表里把它摘下来并 delete，返回 true
        // 找不到 -> 返回 false
        bool Erase(const K& key)
        {
            KeyofType koft;
            Hash hash;
            // 先算桶号，再从该桶的链表头开始遍历
            // 单链表删除节点需要知道前一个节点，所以用 prev 记录 cur 的前驱
            size_t hashi = hash(key) % _tables.size();
            Node* cur = _tables[hashi];
            Node* prev = nullptr;
            while (cur)
            {
                if (koft(cur->_data) == key)
                {
                    // 删除节点：让前一个节点跳过 cur，指向 cur 后面
                    if (prev == nullptr)
                    {
                        _tables[hashi] = cur->_next;   // 删除头节点：桶指针直接指向第二个节点
                    }
                    else
                    {
                        prev->_next = cur->_next;      // 删除中间/尾部节点：prev 跳过 cur
                    }
                    delete cur;   // 释放节点内存
                    --_n;         // 有效元素个数 -1
                    return true;
                }
                prev = cur;       // 记录前驱，继续往后走
                cur = cur->_next;
            }
            return false;   // 没找到
        }

        // 打印每个桶里的链表
        // 输出格式：每行一个桶 [桶号] 链表中的数据 ...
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
                    PrintData(cur->_data);
                    std::cout << " ";
                    cur = cur->_next;
                }
                std::cout << std::endl;
            }
        }

    private:
        std::vector<Node*> _tables;   // 桶数组，每个桶存一条单链表的头指针（空桶存 nullptr）
        size_t _n;                    // 有效元素个数（所有链表里的节点总数）
    };
}
