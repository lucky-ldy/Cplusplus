#include "HashTable.h"

// unordered_set 的简化封装：底层用链地址法哈希表
// 表里存的数据就是 key 本身，通过 SetKeyofT 把 key 取出来交给哈希表
namespace ldy
{
    template<class K>
    class unordered_set
    {
        // KeyofType 仿函数：set 里存的就是 key 本身，直接返回
        struct SetKeyofT
        {
            const K& operator()(const K& key) const
            {
                return key;
            }
        };

    public:
        // 迭代器类型直接复用底层哈希表的迭代器，解引用得到 key
        typedef typename link_addressing::HashTable<K, K, SetKeyofT>::iterator iterator;

        iterator begin()
        {
            return _ht.begin();   // 指向第一个元素
        }

        iterator end()
        {
            return _ht.end();     // 末尾（空迭代器）
        }

        // 插入 key：已存在返回 false
        bool insert(const K& key)
        {
            return _ht.Insert(key);
        }

        // 删除 key：找不到返回 false
        bool erase(const K& key)
        {
            return _ht.Erase(key);
        }

        // 打印调试：每个桶里的 key
        void Print() const
        {
            _ht.Print();
        }

    private:
        // K: key 类型；K: 表里存的数据类型；SetKeyofT: 取 key 的仿函数
        link_addressing::HashTable<K, K, SetKeyofT> _ht;   // 链地址法哈希表
    };
}
