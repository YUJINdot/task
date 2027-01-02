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

// 打印一条记录的全部字段
void printItem(const item *p)
{
    if (p == NULL) return;
    cout << p->id << " " << p->type << " " << p->name << " "
         << p->feature << " " << p->contact << " "
         << p->date << " " << p->status << " " << p->place << endl;
}

// 统一成功/失败提示
void printResult(const string &msg, bool success)
{
    cout << (success ? "[成功] " : "[失败] ") << msg << endl;
}

// 读整数，非法输入循环重输（clear + ignore 防死循环）
int readInt(const string &prompt)
{
    int x = 0;
    while (true)
    {
        cout << prompt;
        if (cin >> x) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return x;
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "输入无效，请输入一个整数！" << endl;
    }
}

// 读一行字符串，先吃掉残留换行
string readString(const string &prompt)
{
    cout << prompt;
    string s;
    getline(cin, s);
    return s;
}

// 读一条记录的 7 个字段并校验，合法返回 true
bool readItemInput(string &type, string &name, string &feature, string &contact, string &date, string &place)
{
    type = readString("类型（失物/招领）：");
    if (type != "失物" && type != "招领")
    {
        cout << "类型非法，只能是「失物」或「招领」" << endl;
        return false;
    }
    name = readString("物品名称：");
    feature = readString("物品特征：");
    contact = readString("联系人：");
    date = readString("发布日期（YYYY-MM-DD）：");
    place = readString("地点：");
    if (date.size() != 10 || date[4] != '-' || date[7] != '-')
    {
        cout << "日期格式非法，应为 YYYY-MM-DD" << endl;
        return false;
    }
    for (int i = 0; i < 10; i++)
    {
        if (i == 4 || i == 7) continue;
        if (date[i] < '0' || date[i] > '9')
        {
            cout << "日期格式非法，应为 YYYY-MM-DD" << endl;
            return false;
        }
    }
    int y = (date[0] - '0') * 1000 + (date[1] - '0') * 100 + (date[2] - '0') * 10 + (date[3] - '0');
    int m = (date[5] - '0') * 10 + (date[6] - '0');
    int d = (date[8] - '0') * 10 + (date[9] - '0');
    static const int days[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (y < 1 || m < 1 || m > 12 || d < 1)
    {
        cout << "日期数值非法，请检查年月日" << endl;
        return false;
    }
    int maxDay = days[m];
    bool leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
    if (m == 2 && leap) maxDay = 29;
    if (d > maxDay)
    {
        cout << "日期数值非法，请检查年月日" << endl;
        return false;
    }
    return true;
}

// 打印三项统计
void printStats(int lostCount, int foundCount, int claimedCount)
{
    cout << "失物总数:" << lostCount
         << " | 招领总数:" << foundCount
         << " | 成功认领数量:" << claimedCount << endl;
}
