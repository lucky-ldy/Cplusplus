#include "HashTable.h"

// unordered_map 的简化封装：底层用链地址法哈希表
// 表里存的数据是 pair<K, V>，通过 MapKeyofT 把 key 取出来交给哈希表
namespace ldy
{
    // 第三个模板参数 Hash 是哈希函数，默认 HashFunc<K>（和底层 HashTable 保持传递）
    template<class K, class V, class Hash = HashFunc<K>>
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
        typedef typename link_addressing::HashTable<K, std::pair<K, V>, MapKeyofT, Hash>::iterator iterator;
        // const 迭代器：只能读，不能修改元素
        typedef typename link_addressing::HashTable<K, std::pair<K, V>, MapKeyofT, Hash>::const_iterator const_iterator;

        iterator begin()
        {
            return _ht.begin();   // 指向第一个元素
        }

        iterator end()
        {
            return _ht.end();     // 末尾（空迭代器）
        }

        // const_begin()：const 对象遍历用的起始迭代器，只能读
        const_iterator const_begin() const
        {
            return _ht.const_begin();   // 指向第一个元素
        }

        // const_end()：const 对象遍历用的结束迭代器
        const_iterator const_end() const
        {
            return _ht.const_end();     // 末尾（空迭代器）
        }

        // 插入键值对：返回 pair<迭代器, bool>
        // bool 为 true 表示插入成功，false 表示 key 已存在（迭代器指向已有元素）
        std::pair<iterator, bool> insert(const std::pair<K, V>& kv)
        {
            return _ht.Insert(kv);
        }

        // 查找 key：找到返回指向该元素的迭代器，找不到返回 end()
        iterator find(const K& key)
        {
            auto* p = _ht.Find(key);
            if (p == nullptr)
            {
                return end();
            }
            return iterator(p, &_ht);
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
        link_addressing::HashTable<K, std::pair<K, V>, MapKeyofT, Hash> _ht;   // 链地址法哈希表
    };
}
