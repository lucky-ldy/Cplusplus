#include "HashTable.h"

// unordered_map 的简化封装：底层用链地址法哈希表
// 表里存的数据是 pair<K, V>，通过 MapKeyofT 把 key 取出来交给哈希表
namespace ldy
{
    template<class K, class V>
    class unordered_map
    {
        // KeyofType 仿函数：从 map 存的 pair<K, V> 里取出 key
        struct MapKeyofT
        {
            const K& operator()(const std::pair<K, V>& kv) const
            {
                return kv.first;
            }
        };

    public:
        // 迭代器类型直接复用底层哈希表的迭代器
        // 解引用得到 pair<K, V>，用 it->first / it->second 访问键和值
        typedef typename link_addressing::HashTable<K, std::pair<K, V>, MapKeyofT>::iterator iterator;

        iterator begin()
        {
            return _ht.begin();   // 指向第一个元素
        }

        iterator end()
        {
            return _ht.end();     // 末尾（空迭代器）
        }

        // 插入键值对：key 已存在返回 false
        bool insert(const std::pair<K, V>& kv)
        {
            return _ht.Insert(kv);
        }

        // 按 key 删除：找不到返回 false
        bool erase(const K& key)
        {
            return _ht.Erase(key);
        }

        // 打印调试：每个桶里的 key -> value
        void Print() const
        {
            _ht.Print();
        }

    private:
        // K: key 类型；pair<K, V>: 表里存的数据类型；MapKeyofT: 取 key 的仿函数
        // Hash 用默认的 HashFunc<K>
        link_addressing::HashTable<K, std::pair<K, V>, MapKeyofT> _ht;   // 链地址法哈希表
    };
}
