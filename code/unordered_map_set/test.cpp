#include<iostream>
#include<unordered_set>
#include<unordered_map>
#include<set>
#include<vector>
using namespace std;


//无序集合和有序集合的性能对比
int test_set2()
{
	const size_t N = 1000000;
	unordered_set<int> us;
	set<int> s;

	vector<int> v;
	v.reserve(N);
	srand(time(0));
	for (size_t i = 0; i < N; ++i)
	{
		//v.push_back(rand()); // N比较大时，重复值比较多
		v.push_back(rand() + i); // 重复值相对少
		//v.push_back(i); // 没有重复，有序
	}

	size_t begin1 = clock();
	for (auto e : v)
	{
		s.insert(e);
	}
	size_t end1 = clock();
	cout << "set insert:" << end1 - begin1 << endl;

	size_t begin2 = clock();
	us.reserve(N);
	for (auto e : v)
	{
		us.insert(e);
	}
	size_t end2 = clock();
	cout << "unordered_set insert:" << end2 - begin2 << endl;

	int m1 = 0;
	size_t begin3 = clock();
	for (auto e : v)
	{
		auto ret = s.find(e);
		if (ret != s.end())
		{
			++m1;
		}
	}
	size_t end3 = clock();
	cout << "set find:" << end3 - begin3 << "->" << m1 << endl;

	int m2 = 0;
	size_t begin4 = clock();
	for (auto e : v)
	{
		auto ret = us.find(e);
		if (ret != us.end())
		{
			++m2;
		}
	}
	size_t end4 = clock();

	cout << "unorered_set find:" << end4 - begin4 << "->" << m2 << endl;
	cout << "插入数据个数：" << s.size() << endl;
	cout << "插入数据个数：" << us.size() << endl << endl;

	size_t begin5 = clock();
	for (auto e : v)
	{
		s.erase(e);
	}
	size_t end5 = clock();
	cout << "set erase:" << end5 - begin5 << endl;

	size_t begin6 = clock();
	for (auto e : v)
	{
		us.erase(e);
	}
	size_t end6 = clock();
	cout << "unordered_set erase:" << end6 - begin6 << endl << endl;

	return 0;
}


// int main()
// {
//     unordered_set<int> s;
//     s.insert(1);
//     s.insert(2);
//     s.insert(3);
//     for(auto i:s)
//     {
//         cout<<i<<endl;
//     }
//     return 0;

//     test_set2();

//     string arr[] = { "苹果", "西瓜", "苹果", "西瓜", "苹果", "苹果", "西瓜","苹果", "香蕉", "苹果", "香蕉" };
// 	unordered_map<string, int> countMap;
// 	for (const auto& str : arr) 
//     {
// 		countMap[str]++;
// 	}

// 	for (const auto& e : countMap)
// 	{
// 		cout << e.first << ":" << e.second << endl;
// 	}
// 	cout << endl;

// 	unordered_map<string, int>::iterator mit = countMap.begin();
// 	while (mit != countMap.end()) {
// 		cout << mit->first << ":" << mit->second << endl;
// 		++mit;
// 	}
// 	cout << endl;

// 	return 0;

// }

//哈希表实现
// 哈希(hash)也称散列，是一种组织数据的方式。从译名来看，有散乱排列的意思。
// 本质就是通过哈希函数把关键字Key跟存储位置建立映射关系，查找时通过这个哈希函数计算出Key存储的位置，进行快速查找。

//哈希冲突
//两个不同的 key，经过哈希函数算出来的桶位置相同，就叫哈希冲突（哈希碰撞）。

//实践中哈希表一般还是选择除法散列法作为哈希函数，
//当然哈希表无论选择什么哈希函数也避免不了冲突，那么插入数据时，如何解决冲突呢？

//主要有两种方法，开放定址法和链地址法。

// ===== 开放定址法演示（线性探测） =====
// 把 {19, 30, 5, 36, 13, 20, 21, 12} 按顺序依次插入 M=11 的哈希表（桶下标 0~10）
// 规则 1：每个数的“老家” = key % 11
// 规则 2：老家被占了，就往后 +1 找空位，到 10 之后绕回 0（环形）
//
// h(19)=8, h(30)=8, h(5)=5, h(36)=3, h(13)=2, h(20)=9, h(21)=10, h(12)=1
//
// 插入过程：
// 19 -> 老家 8 空着                  -> 放 8
// 30 -> 老家 8 被 19 占了，试 9       -> 放 9
// 5  -> 老家 5 空着                  -> 放 5
// 36 -> 老家 3 空着                  -> 放 3
// 13 -> 老家 2 空着                  -> 放 2
// 20 -> 老家 9 被 30 占了，试 10      -> 放 10
// 21 -> 老家 10 被 20 占了，绕回 0    -> 放 0
// 12 -> 老家 1 空着                  -> 放 1
//
// 最终结果：
// 下标:  0   1   2   3   4   5   6   7   8   9   10
// 元素: 21  12  13  36  空   5  空  空  19  30  20
//
// 注意：21 的 h(21)=10 却放在 0，20 的 h(20)=9 却放在 10，
// 都是老家被占、被冲突一步步“挤”过去的，不是随机放的。
// 8、9、10、0 连成一片，这就是线性探测的“聚集”现象。
// （C++ 的 unordered_set / unordered_map 用的是链地址法，不是这种线性探测）
//线性探测太容易产生群集和堆积

//下面演示二次探测
// ===== 二次探测演示 =====
// 规则：从冲突位置开始，按二次方跳跃式向左右探测，直到找到空位；
//       往右走到表尾就回绕到表头，往左走到表头就回绕到表尾。
// 公式：hash0 = key % M
//       hashi = (hash0 ± i^2) % M，i = {1, 2, 3, ..., M/2}
//       注意：算 (hash0 - i^2) % M 时如果 hashi < 0，需要 hashi += M
//
// 演示：{19, 30, 52, 63, 11, 22} 依次插入 M=11 的表中
// h(19)=8, h(30)=8, h(52)=8, h(63)=8, h(11)=0, h(22)=0
//
// 插入过程：
// 19 -> h=8 空着                        -> 放 8
// 30 -> 8 冲突，试 8-1=7                -> 放 7
// 52 -> 8 冲突，7 也冲突，试 8+1=9       -> 放 9
// 63 -> 8、7、9 都冲突，试 8+4=12%11=1   -> 放 1
// 11 -> h=0 空着                        -> 放 0
// 22 -> 0 冲突，试 0-1=-1+11=10          -> 放 10
//
// 最终结果：
// 下标:  0   1   2   3   4   5   6   7   8   9   10
// 元素:  11  63  空  空  空  空  空  30  19  52  22
//
// 对比线性探测：线性探测每次 +1 一步步挪，容易连成一片（聚集）；
// 二次探测按 1、4、9... 跳着挪，冲突散得更开，减少聚集。
// M=11 时 i 取 1~5（M/2），±i^2 正好能覆盖表中所有非 0 位置。

// ===== 双重散列演示 =====
// 规则：冲突时不再固定 +1 或 ±i^2，而是用第二个哈希函数 h2(key) 算出步长（偏移量），
//       探测位置 = (h1(key) + i * h2(key)) % M，i = 0, 1, 2, ...
// 要求：h2(key) 不能为 0，且要和表长 M 互质（M 取质数时 1~M-1 都和 M 互质）
//
// 演示：{19, 30, 52, 74} 依次插入 M=11 的表中
// h1(key) = key % 11，h2(key) = key % 10 + 1
//
// 插入过程：
// 19 -> h1=8，h2=19%10+1=10；8 空着                    -> 放 8
// 30 -> h1=8，h2=30%10+1=1；8 冲突，8+1*1=9            -> 放 9
// 52 -> h1=8，h2=52%10+1=3；8 冲突，8+1*3=11%11=0      -> 放 0
// 74 -> h1=8，h2=74%10+1=5；8 冲突，8+1*5=13%11=2      -> 放 2
//
// 最终结果：
// 下标:  0   1   2   3   4   5   6   7   8   9   10
// 元素: 52  空  74  空  空  空  空  空  19  30  空
//
// 注意：19、30、52、74 的 h1 都是 8，但 h2 各不相同（10、1、3、5），
// 所以被“弹”到了 8、9、0、2 四个不同的位置 —— 步长跟着 key 走，冲突散得最开。
// 对比：线性探测步长固定 +1；二次探测步长固定 ±1、±4、±9...；双重散列步长 = h2(key)。
// 同属开放定址法：删除要用墓碑，负载因子要 < 1。


//--------------------------------链地址法--------------------------------

// ===== 链地址法演示 =====
// 思路：每个桶不直接存元素，而是挂一条链表；冲突的元素都挂到同一个桶的链表里
//       （也叫拉链法、哈希桶）
// 操作：
//   插入：算 hash(key) % M 找到桶号，把节点头插/尾插到该桶的链表中
//   查找：算桶号 -> 遍历该桶链表，逐个比较 key
//   删除：在该桶链表中找到节点并删除
//
// 演示：{19, 30, 52, 74} 依次插入 M=11 的表中，h(key) = key % 11
// h(19)=8, h(30)=8, h(52)=8, h(74)=8 -> 全部冲突，都挂在 8 号桶
//
// 最终结果：
// 桶[8]: 19 -> 30 -> 52 -> 74    （其余桶 0~7、9、10 都是空的）
// 下标:   0    1    2    3    4    5    6    7        8          9    10
// 桶:    [空] [空] [空] [空] [空] [空] [空] [空] [19/30/52/74] [空] [空]
//
// 对比开放定址法：
//   1. 冲突元素挂在链表里，不去占别人的桶位置，所以没有“聚集”问题
//   2. 负载因子可以 > 1（元素数可以比桶数多），只要链表变长
//   3. 每个节点多一个 next 指针开销；链表节点分散，缓存不友好
//   4. 删除直接删节点，不需要墓碑
//   5. 链表太长会退化：查找从 O(1) 变成 O(链表长度)，最坏 O(N)
//      所以仍然需要好哈希函数 + 控制负载因子、rehash 扩容
// C++ 的 unordered_set / unordered_map 底层用的就是链地址法：
//   - libstdc++（GCC）：所有节点串成一条单链表，桶指向链表中的节点
//     （之前插入 1、2、3 遍历输出是 3 2 1，就是这个实现细节导致的）
//   - MSVC：每个桶挂一个 std::list



#include "HashTable.h"	


// KeyofType functor: get key from data
struct MapKeyofT
{
	const int& operator()(const pair<int, int>& kv) const
	{
		return kv.first;
	}
};

// int main()
// {
// 	int a[] = { 19, 30, 5, 36, 13, 20, 21, 12 };
// 	open_addressing::HashTable<int, int> ht(11);
// 	for(auto e : a)
// 	{
// 		ht.Insert({ e, e });
// 	}

// 	ht.Print();
// 	cout << endl;

// 	int b[] = { 19, 30, 5, 36, 13, 20, 21, 12 ,24 , 96};
// 	link_addressing::HashTable<int, pair<int, int>, MapKeyofT> ht2(11);
// 	for(auto e : b)
// 	{
// 		ht2.Insert({ e, e });
// 	}
// 	ht2.Print(); 
// 	cout << endl;

// 	cout << "Find 30 ? " << ht2.Find(30)  << endl;
// 	ht2.Erase(30);
// 	cout << "Erase 30 ? " << ht2.Find(30)  << endl;
// 	ht2.Print();
// 	cout << endl;

// 	cout << "Find 24 ? " << ht2.Find(24)  << endl;
// 	ht2.Erase(24);
// 	cout << "Erase 24 ? " << ht2.Find(24)  << endl;
// 	ht2.Print();
// 	return 0;  
// }  

#include "unordered_map.h"
#include "unordered_set.h"



int main()
{
	// ===== 测试 unordered_set：插入、打印、删除、迭代器遍历 =====
	ldy::unordered_set<int> us;
	us.insert(1);
	us.insert(2);
	us.insert(3);
	us.Print();
	cout << endl;
	// 删除 key = 1 的元素
	us.erase(1);

	// 用迭代器遍历 set（1 已删掉，应输出 2、3），*it 取到的就是 key
	ldy::unordered_set<int>::iterator it = us.begin();
	while(it != us.end())
	{
		cout << *it << endl;
		it++;
	}

	// ===== 测试 unordered_map：插入、打印、迭代器遍历 =====
	ldy::unordered_map<int, int> um;
	um.insert({ 1, 1 });
	um.insert({ 2, 2 });
	um.insert({ 3, 3 });
	um.Print();
	cout << endl;

	// 用迭代器遍历 map：it2->first 是 key，it2->second 是 value
	ldy::unordered_map<int, int>::iterator it2 = um.begin();
	while(it2 != um.end())
	{
		// cout << it2->first << endl;
		// it2++;
		//key 不能改变，只能改变 value 
		it2->second++;
		cout << it2->first << ":" << it2->second << endl;
		it2++;
	}	
	cout << endl;


	return 0; 
}