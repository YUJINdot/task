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

// 筛选入口：下级为同级的筛选条件（按类型 / 按状态），直接复用现有函数
void filterMenu(item *head)
{
    int c;
    while (true)
    {
        cout << endl << "===== 筛选 =====" << endl;
        cout << "1. 按类型（失物/招领）" << endl;
        cout << "2. 按状态（未认领/已认领）" << endl;
        cout << "0. 返回主菜单" << endl;
        cout << "请选择：";
        if (!(cin >> c))                     // 非数字输入容错
        {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "输入错误，请输入数字" << endl;
            continue;
        }
        if (c == 0) return;
        switch (c)
        {
        case 1: searchByType(head);   break;
        case 2: searchByStatus(head); break;
        default: cout << "无效选择，请重新输入" << endl;
        }
    }
}
