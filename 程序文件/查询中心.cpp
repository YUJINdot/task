#include <bits/stdc++.h>
using namespace std;

struct item {
    int id;
    string type;
    string name;
    string feature;
    string contact;
    string date;
    string status;
    string place;
    item *next;
};

item *ItemList();                                                                                                    //读取文件建链
void insertTail(item *&head, int id, string type, string name, string feature, string contact, string date, string place); //发布函数
void findByName(item *head);                                                                                         //按名称查找
void findByPlace(item *head);                                                                                        //按地点模糊查询
void searchByType(item *head);                                                                                       //按失物/招领查找
void searchByStatus(item *head);                                                                                     //按状态查找
void fuzzySearch(item *head);                                                                                        //关键词模糊搜索
void turn(item *a, item *b);                                                                                         //交换节点数据
void sortByDate(item *head);                                                                                         //按日期排序
void sortByDateDesc(item *head);                                                                                     //按日期倒序排序
void claimById(item *head);                                                                                          //认领
void deleteById(item *&head);                                                                                            //删除
int getNextId(item *head);                                                                                           //求下一个编号
void publishItem(item *&head);                                                                                       //发布记录
void showMenu();                                                                                                     //显示菜单
void freeList(item *&head);                                                                                          //释放链表
item *findById(item *head, int id);                                                                                  //按编号查找
void updateById(item *head);                                                                                         //修改记录
void saveToFile(item *head);                                                                                         //保存
void countStats(item *head);                                                                                         //统计
void printItem(const item *p);                                                                                       //打印单条
void printResult(const string &msg, bool success);                                                                   //提示
int readInt(const string &prompt);                                                                                   //读整数
string readString(const string &prompt);                                                                             //读一行
bool readItemInput(string &type, string &name, string &feature, string &contact, string &date, string &place);       //读记录字段
void printStats(int lostCount, int foundCount, int claimedCount);                                                    //打印统计
void queryItems(item *head, const string &mode, const string &keyword, const string &placeKeyword, const string &type, const string &status);    //查询内核
string readFilter(const string &prompt, const string &kind);                                                         //读筛选
void queryCenter(item *head);                                                                                        //查询中心
void filterMenu(item *head);                                                                                         //筛选入口

// 通用查询内核：一次遍历同时判断搜索词 + 地点 + 类型 + 状态（AND 组合）
void queryItems(item *head, const string &mode, const string &keyword,
                const string &placeKeyword, const string &type, const string &status)
{
    int n = 0;
    for (item *p = head; p; p = p->next)
    {
        bool hitSearch = (mode == "all")
            || (mode == "name"  && p->name == keyword)
            || (mode == "fuzzy" && (p->name.find(keyword) != string::npos
                                 || p->feature.find(keyword) != string::npos));
        bool hitType   = (type   == "全部" || p->type   == type);
        bool hitStatus = (status == "全部" || p->status == status);
        bool hitPlace  = (placeKeyword.empty() || p->place.find(placeKeyword) != string::npos);
        if (hitSearch && hitPlace && hitType && hitStatus)
        {
            printItem(p);
            ++n;
        }
    }
    cout << "共 " << n << " 条";
    if (n == 0) cout << "（未找到）";
    cout << endl;
}

// 读一个筛选条件：空输入或「全部」视为不限，非法值循环重输
string readFilter(const string &prompt, const string &kind)
{
    while (true)
    {
        string v = readString(prompt);
        if (v.empty() || v == "全部") return "全部";
        if (kind == "type"   && (v == "失物" || v == "招领"))     return v;
        if (kind == "status" && (v == "未认领" || v == "已认领")) return v;
        cout << "输入无效，请重新输入" << endl;
    }
}

// 查询中心：搜索方式同级 + 范围筛选可叠加
void queryCenter(item *head)
{
    int mode;
    string keyword, placeKeyword, type, status;
    cout << endl << "===== 查询中心 =====" << endl;
    cout << "① 搜索方式：" << endl;
    cout << "  1. 按名称精确" << endl;
    cout << "  2. 关键词模糊（名称/特征）" << endl;
    cout << "  3. 不设搜索词（仅按筛选浏览）" << endl;
    cout << "请选择搜索方式：";
    if (!(cin >> mode))
    {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "输入错误，请输入数字" << endl;
        return;
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');   // 清理该行剩余

    string m = "all";
    if (mode == 1)
    {
        m = "name";
        keyword = readString("请输入物品名称：");
    }
    else if (mode == 2)
    {
        m = "fuzzy";
        keyword = readString("请输入关键词：");
    }
    else if (mode != 3)
    {
        cout << "无效选择，已按不设搜索词处理" << endl;
    }

    placeKeyword = readString("② 地点关键词（回车默认不限）：");
    type   = readFilter("③ 类型筛选（全部/失物/招领，回车默认全部）：", "type");
    status = readFilter("④ 状态筛选（全部/未认领/已认领，回车默认全部）：", "status");

    cout << "---------- 查询结果 ----------" << endl;
    queryItems(head, m, keyword, placeKeyword, type, status);
}
