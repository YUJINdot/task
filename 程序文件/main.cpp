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
    item *next;
};

item *ItemList();                                                                                                    //读取文件建链
void insertTail(item *&head, int id, string type, string name, string feature, string contact, string date);         //发布函数
void findByName(item *head);                                                                                         //按名称查找
void searchByType(item *head);                                                                                       //按失物/招领查找
void searchByStatus(item *head);                                                                                     //按状态查找
void fuzzySearch(item *head);                                                                                        //关键词模糊搜索
void turn(item *a, item *b);                                                                                         //交换节点数据
void sortByDate(item *head);                                                                                         //按日期排序
void claimById(item *head);                                                                                          //认领
void deleteById(item *&head);                                                                                            //删除
void filterMenu(item *head);                                                                                        //筛选入口
void updateById(item *head);                                                                                         //修改记录
void queryCenter(item *head);                                                                                        //查询中心
void countStats(item *head);                                                                                          //统计
void saveToFile(item *head);                                                                                          //保存

// 求当前最大编号，新记录在其基础上 +1
int getNextId(item *head)
{
    int maxId = 1000;
    for (item *p = head; p; p = p->next)
    {
        if (p->id > maxId) maxId = p->id;
    }
    return maxId + 1;
}

// 发布一条新记录
void publishItem(item *&head)
{
    int id = getNextId(head);
    string type, name, feature, contact, date;
    cout << "请输入类别（失物/招领）：";
    cin >> type;
    cout << "请输入物品名称：";
    cin >> name;
    cout << "请输入特征（英文逗号分隔，如 黑色,入耳式）：";
    cin >> feature;
    cout << "请输入联系方式：";
    cin >> contact;
    cout << "请输入日期（YYYY-MM-DD）：";
    cin >> date;

    insertTail(head, id, type, name, feature, contact, date);
    cout << "发布成功，编号：" << id << endl;
}

// 显示菜单
void showMenu()
{
    cout << endl << "===== 校园失物招领登记系统 =====" << endl;
    cout << "1. 发布物品" << endl;
    cout << "2. 删除记录" << endl;
    cout << "3. 查询" << endl;
    cout << "4. 修改记录" << endl;
    cout << "5. 按日期排序" << endl;
    cout << "6. 认领物品" << endl;
    cout << "7. 统计" << endl;
    cout << "8. 保存" << endl;
    cout << "0. 退出" << endl;
    cout << "请选择功能：";
}

// 释放链表内存
void freeList(item *&head)
{
    while (head != NULL)
    {
        item *p = head;
        head = head->next;
        delete p;
    }
}

int main()
{
    item *head = ItemList();                 // 从同文件夹 data.txt 读取并建链

    int choice;
    while (true)
    {
        showMenu();
        if (!(cin >> choice))                // 非数字输入容错
        {
            if (cin.eof()) break;            // 输入流结束，直接退出
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "输入错误，请输入数字" << endl;
            continue;
        }

        switch (choice)
        {
        case 1: publishItem(head);     saveToFile(head); break;   // 发布后自动保存
        case 2: deleteById(head);      saveToFile(head); break;   // 删除后自动保存
        case 3: queryCenter(head);     break;
        case 4: updateById(head);      saveToFile(head); break;   // 修改后自动保存
        case 5: sortByDate(head);      saveToFile(head); break;   // 排序后自动保存
        case 6: claimById(head);       saveToFile(head); break;   // 认领后自动保存
        case 7: countStats(head);      break;
        case 8: saveToFile(head);      break;
        case 0:
            freeList(head);
            cout << "已退出，再见" << endl;
            return 0;
        default:
            cout << "无效选择，请重新输入" << endl;
        }
    }
}
