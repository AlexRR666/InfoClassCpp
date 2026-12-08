#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <random>
#include <fstream>
#include <thread>
#include <chrono>
#include <limits>
#include <cstdlib>
#ifdef _WIN32
    #include <conio.h>
    #include <windows.h>
    #pragma comment(lib, "winmm.a")
#else
    #include <termios.h>
    #include <unistd.h>
#endif
using namespace std;
struct ShopItem {
    string name;
    int price;
    string desc;
    string effectType; // hp, damage, defence, hr, armor, repair
    double value;
    int armorDur;      // armor:耐久上限; repair:每点耐久单价; 其它填0
};
const vector<ShopItem> shopItems = {
    {"小血瓶",       50,  "立即恢复30点生命",              "hp",      30,   0},
    {"大血瓶",       125, "立即恢复80点生命",              "hp",      80,   0},
    {"铁剑",         250, "永久增加2点攻击",               "damage",  2,    0},
    {"皮甲",         225, "永久增加1%防御",                "defence", 3,    0},
    {"再生戒指",     300, "每步多恢复0.5血",               "hr",      0.5,  0},
    {"瞬间生命恢复", 500, "生命值完全恢复",                "hp",      999,  0},
    {"不死图腾",     750, "在死亡时救你",                  "can_die", 1,    0},
    {"布甲",         150, "穿上提供2%防御(耐久30)",        "armor",   2,    30},
    {"铁甲",         400, "穿上提供5%防御(耐久60)",        "armor",   5,    60},
    {"精钢甲",       800, "穿上提供9%防御(耐久100)",       "armor",   9,    100},
    {"修理盾甲",     0,   "恢复盾甲耐久, 每点耐久3金",     "repair",  3,    0},
};
const int MAX_LAYER = 10;
string mp[MAX_LAYER][5009];
int   layerSpawnX[MAX_LAYER];
int   layerSpawnY[MAX_LAYER];
bool  layerReady[MAX_LAYER] = {};
const int hp_e[6] = {5,10,22,35,50,65};
const double damage_x[6] = {1,3,5,7,11,15};
const int add_xp[6] = {1,2,4,8,16,32};
const int add_money[6] = {5,10,15,25,35,50};
const int chest[12] = {5,5,5,5,6,6,6,7,7,8,8,9};
#define endl '\n'
#define RESET   "\033[0m"
#define BOLD    "\033[1m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"
int get_ch() {
    #ifdef _WIN32
        return _getch();
    #else
        struct termios oldt, newt;
        int ch;
        tcgetattr(STDIN_FILENO, &oldt);
        newt = oldt;
        newt.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &newt);
        ch = getchar();
        tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
        return ch;
    #endif
}
void clear(){
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif
}
random_device rd;
mt19937 gen(rd());
struct node{
    int x,y;
};
struct Player{
    node pos;
    double hp;
    int level;
    int money;
    int xp;
    double damage;
    double hr;
    double defence;
    int can_die;
    string armorName;
    double armorDef;
    double armorMax;
    double armorDur;
    vector<int> effects;
    Player() : hp(100.0), level(100), money(0), xp(0), damage(1),defence(0),hr(1),can_die(0),
               armorName(""), armorDef(0), armorMax(0), armorDur(0) {}
    double armorDefense(){
        if(armorMax <= 0 || armorDur <= 0) return 0;
        return armorDef * (armorDur / armorMax);
    }
};
Player player;
int rdm(int start,int end){
    uniform_int_distribution<int> dis_int(start, end);
    return dis_int(gen);
}
const int LAYER_GAP = 10;
int curLayer = 0;
string layerTitle(int l){
    static const string names[MAX_LAYER] = {
        "轻盈平原", "幽冥洞穴", "熔火深渊", "霜冻冰原", "雷霆废墟",
        "血色王座", "虚空尽头", "星陨之海", "混沌回廊", "永恒王城"
    };
    if(l < 0) l = 0;
    if(l >= MAX_LAYER) l = MAX_LAYER - 1;
    return names[l];
}
string portalColor(int l){
    static const string colors[MAX_LAYER] = {
        GREEN, CYAN, BLUE, MAGENTA, YELLOW,
        RED, BOLD RED, BOLD GREEN, BOLD CYAN, BOLD MAGENTA
    };
    if(l < 0) l = 0;
    if(l >= MAX_LAYER) l = MAX_LAYER - 1;
    return colors[l];
}
char layerChar(int l){ return (l == 9) ? '0' : char('1' + l); }
bool isPortalChar(char c){ return c == '0' || (c >= '1' && c <= '9'); }
int  charToLayer(char c){ return (c == '0') ? 9 : int(c - '1'); }
double layerHpMul(int l){ return 1.0 + 0.75 * l; }
double layerDmgMul(int l){ return 1.0 + 0.55 * l; }
double layerRewardMul(int l){ return 1.0 + 0.70 * l; }
int unlockedLayer(){
    return min(MAX_LAYER - 1, player.level / LAYER_GAP);
}
const string CITY_BASE[10] = {
    "##################################################",
    "#                                                #",
    "#            S                                   #",
    "#                                                #",
    "#                                                #",
    "#                                                #",
    "#                                                #",
    "#                                                #",
    "#                                                #",
    "##################################################"
};
string main_city[10];
void buildCity(){
    for(int i = 0;i < 10;i++) main_city[i] = CITY_BASE[i];
    int up = unlockedLayer();
    for(int l = 0;l <= up && l < MAX_LAYER;l++){
        int col = 4 + l*4;
        if(col > 48) break;
        main_city[6][col] = layerChar(l);
    }
}
void drawCity(int cx,int cy){
    for(int i = max(0, cx-10); i < min(cx+10, 10); i++){
        for(int j = max(0, cy-10); j < min(cy+10, 50); j++){
            if(i == cx && j == cy) cout << BOLD << GREEN << "@" << RESET << " ";
            else if(isPortalChar(main_city[i][j])){
                int l = charToLayer(main_city[i][j]);
                cout << portalColor(l) << main_city[i][j] << RESET << " ";
            }
            else cout << main_city[i][j] << " ";
        }
        cout << endl;
    }
}
void drawCityTips(){
    cout << "--- 主城 (踩到 S 进商店, 踩到数字进传送门) ---" << endl;
    cout << "W/A/S/D 移动" << endl;
    cout << "踩到S进商店" << endl;
    cout << "已开启的传送门 (每提升" << LAYER_GAP << "级解锁下一层):" << endl;
    for(int l = 0;l <= unlockedLayer();l++){
        printf("  ");
        cout << portalColor(l) << layerChar(l) << RESET << " ";
        printf("第%d层 %-5s 怪物血量x%.2f 怪物攻击x%.2f 奖励x%.2f\n",
            l+1, layerTitle(l).c_str(), layerHpMul(l), layerDmgMul(l), layerRewardMul(l));
    }
    if(unlockedLayer() < MAX_LAYER - 1)
        printf("升到 %d 级可开启下一层传送门。\n", (unlockedLayer()+1)*LAYER_GAP);
    else
        cout << "全部传送门均已开启" << endl;
}
void openShop() {
    clear();
    int selected = 0;
    while(true) {
        cout << BOLD << CYAN << "====== 商店 ======" << RESET << endl;
        cout << YELLOW << "当前金币: " << player.money << RESET << endl;
        cout << "------------------------" << endl;
        for(int i = max(0,selected-5); i <min((int)shopItems.size(),selected+5); i++) {
            if(i == selected) {
                cout << BOLD << "> ";
            } else {
                cout << "  ";
            }
            cout << GREEN << shopItems[i].name << RESET 
                 << " (" << YELLOW << shopItems[i].price << "G" << RESET << ")" << endl;
            cout << "    " << shopItems[i].desc << endl;
        }
        cout << "------------------------" << endl;
        cout << "W/S 上下选中, E 确认购买, 按 Q 退出" << endl;
        char op = get_ch();
        if(op == 'q' || op == 'Q') break;
        if(op == 'w' || op == 'W') {
            selected = max(0, selected - 1);
        } else if(op == 's' || op == 'S') {
            selected = min((int)shopItems.size() - 1, selected + 1);
        } else if(op == 'e' || op == 'E') {
            const ShopItem& item = shopItems[selected];
            if(player.money >= item.price) {
                player.money -= item.price;
                if(item.effectType == "hp") {
                    if(item.value > 100) player.hp = 100.0;
                    else player.hp = min(player.hp + item.value, 100.0);
                }
                else if(item.effectType == "damage") {
                    player.damage += item.value;
                }
                else if(item.effectType == "defence") {
                    player.defence += item.value;
                }
                else if(item.effectType == "hr") {
                    player.hr += item.value;
                }
                else if(item.effectType == "can_die") {
                    player.can_die += item.value;
                }
                else if(item.effectType == "armor") {
                    if(!player.armorName.empty() && player.armorDur < player.armorMax)
                        printf("(旧%s的残余耐久已丢弃)\n", player.armorName.c_str());
                    player.armorName = item.name;
                    player.armorDef  = item.value;
                    player.armorMax  = item.armorDur;
                    player.armorDur  = item.armorDur;
                    printf("已穿%s, 防御+%.2f, 耐久%.2f/%.2f\n",
                        item.name.c_str(), player.armorDef, player.armorDur, player.armorMax);
                }
                else if(item.effectType == "repair") {
                    if(player.armorMax <= 0){
                        cout << RED << "你没有穿戴盾甲, 无需修理!" << RESET << endl;
                        this_thread::sleep_for(chrono::milliseconds(500));
                        clear();
                        continue;
                    }
                    if(player.armorDur >= player.armorMax){
                        cout << "盾甲耐久已满, 无需修理!" << endl;
                        this_thread::sleep_for(chrono::milliseconds(500));
                        clear();
                        continue;
                    }
                    int need = (int)(player.armorMax - player.armorDur + 0.999);
                    int cost = (int)(need * item.value + 0.999);
                    if(player.money < cost){
                        cout << RED;
                        printf("修理需要%d金币, 你只有%d金币!\n", cost, player.money);
                        cout << RESET;
                        this_thread::sleep_for(chrono::milliseconds(500));
                        clear();
                        continue;
                    }
                    player.money -= cost;
                    player.armorDur = player.armorMax;
                    printf("修理完成! 花费%d金币, %s耐久恢复至%.2f/%.2f\n",
                        cost, player.armorName.c_str(), player.armorDur, player.armorMax);
                    this_thread::sleep_for(chrono::milliseconds(700));
                    clear();
                    continue;
                }
                cout << GREEN << "购买成功!" << RESET << endl;
                this_thread::sleep_for(chrono::milliseconds(500));

            }
            else{
                cout << RED << "金币不足!" << RESET << endl;
                this_thread::sleep_for(chrono::milliseconds(500));
            }
        }
        clear();
    }
}
void reward(char type){
    static int a[] = {1,1,1,1,1,2};
    int tmp = a[rdm(0,5)];
    int gainXp, gainMoney;
    if('A'<=type&&'E'>=type){
        gainXp = add_xp['E'-type]*tmp;
        gainMoney = add_money['E'-type]*tmp;
    }
    else {
        gainXp = add_xp[5]*tmp;
        gainMoney = add_money[5]*tmp;
    }
    double mul = layerRewardMul(curLayer);
    gainXp = (int)(gainXp * mul);
    gainMoney = (int)(gainMoney * mul);
    player.xp += gainXp;
    player.money += gainMoney;
    printf("战斗胜利！获得 %d 经验, %d 金币 (第%d层奖励加成 x%.2f)\n",
        gainXp, gainMoney, curLayer+1, mul);
}
double damage(char type,double defence){
    double tmp = rdm(7,13)*1.0/10;
    double base;
    if('A'<=type&&'E'>=type){
        base = damage_x['E'-type]*tmp*(1.0-defence*1.0/100);
    }
    else{
        base = damage_x[5]*tmp*(1.0-defence*1.0/100);
    }
    return base * layerDmgMul(curLayer);
}
double hp(char type){
    double tmp = rdm(10,12)*1.0/10;
    double base;
    if('A'<=type&&'E'>=type){
        base = hp_e['E'-type]*tmp;
    }
    else{
        base = hp_e[5]*tmp;
    }
    return base * layerHpMul(curLayer);
}
void spawn_world(int size = 100, int layer = 0){
    if(layer < 0) layer = 0;
    if(layer >= MAX_LAYER) layer = MAX_LAYER - 1;
    if(size > 500) size = 500;
    int shift = min(layer*3, 12);
    int strongShift = min(layer, 3);
    for(int i = 0;i < size;i++){
        mp[layer][i].clear();
        for(int j = 0;j < size;j++){
            int seed = rdm(1,100);
            if(seed<15) mp[layer][i]+= '$';
            else if(seed<30-shift) mp[layer][i]+= ' ';
            else if(seed<60-shift) mp[layer][i]+= 'E';
            else if(seed<75) mp[layer][i]+= 'D';
            else if(seed<85) mp[layer][i]+= 'C';
            else if(seed<93) mp[layer][i]+= 'B';
            else if(seed<98-strongShift) mp[layer][i]+= 'A';
            else mp[layer][i] += 'S';
        }
    }
    char spawnplace = '*';
    int rdmidx, try_times = 0;
    while(spawnplace != ' '){
        try_times++;
        if(try_times >= 500000){
            mp[layer][0][0] = ' ';
            layerSpawnX[layer] = 0;
            layerSpawnY[layer] = 0;
            break;
        }
        rdmidx = rdm(0, size*size - 1);
        spawnplace = mp[layer][rdmidx/size][rdmidx%size];
        layerSpawnX[layer] = rdmidx/size;
        layerSpawnY[layer] = rdmidx%size;
    }
    layerReady[layer] = true;
    printf("第%-2d层 %-4s 地图生成完毕 (%d x %d, 出生点 %d,%d)\n",
        layer+1, layerTitle(layer).c_str(), size, size, layerSpawnX[layer], layerSpawnY[layer]);
}
void generateAllLayers(int size){
    if(size > 500) size = 500;
    if(size < 10) size = 10;
    printf("正在预生成全部 %d 层地图, 请稍候...\n", MAX_LAYER);
    for(int l = 0;l < MAX_LAYER;l++) spawn_world(size, l);
    printf("全部 %d 层地图已生成并常驻内存, 进传送门时无需再生成。\n", MAX_LAYER);
}
void saveGame(int mapsize){
    ofstream out("save.txt");
    out << "V3" << "\n";
    out << mapsize << "\n";
    out << player.level << " " << player.xp << "\n";
    out << player.money << "\n";
    out << player.defence << " " << player.damage << "\n";
    out << player.pos.x << " " << player.pos.y << "\n";
    out << player.hr << "\n";
    out << curLayer << "\n";
    if(player.armorName.empty()) out << "none ";
    else out << player.armorName << " ";
    out << player.armorDef << " " << player.armorMax << " " << player.armorDur << "\n";
    for(int l = 0;l < MAX_LAYER;l++) out << layerSpawnX[l] << " " << layerSpawnY[l] << "\n";
    for(int l = 0;l < MAX_LAYER;l++){
        for(int i = 0;i < mapsize;i++) out << mp[l][i] << "\n";
    }
    out.close();
}
bool loadOldSave(int &mapsize){
    ifstream in("save.txt");
    if(!in) return false;
    int sl = 0;
    in >> mapsize;
    in >> player.level >> player.xp;
    in >> player.money;
    in >> player.defence >> player.damage;
    in >> player.pos.x >> player.pos.y;
    in >> player.hr;
    in.ignore(numeric_limits<streamsize>::max(),'\n');
    if(mapsize < 1 || mapsize > 500){ in.close(); return false; }
    string one[509];
    for(int i = 0;i < mapsize;i++) getline(in, one[i]);
    string an; double ad = 0, am = 0, au = 0;
    if(in >> an >> ad >> am >> au){
        player.armorName = (an == "none" ? string("") : an);
        player.armorDef = ad; player.armorMax = am; player.armorDur = au;
    }
    if(in >> sl) { }
    in.close();
    if(sl < 0 || sl >= MAX_LAYER) sl = 0;
    curLayer = sl;
    for(int i = 0;i < mapsize;i++) mp[sl][i] = one[i];
    layerReady[sl] = true;
    layerSpawnX[sl] = player.pos.x;
    layerSpawnY[sl] = player.pos.y;
    cout << "(检测到旧版单层存档, 已按第" << (sl+1) << "层读入, 其余层将补生成)" << endl;
    return true;
}
bool loadGame(int &mapsize){
    ifstream in("save.txt");
    if(!in) return false;
    string ver;
    in >> ver;
    if(ver != "V3"){ in.close(); return loadOldSave(mapsize); }
    in >> mapsize;
    in >> player.level >> player.xp;
    in >> player.money;
    in >> player.defence >> player.damage;
    in >> player.pos.x >> player.pos.y;
    in >> player.hr;
    in >> curLayer;
    if(curLayer < 0 || curLayer >= MAX_LAYER) curLayer = 0;
    in.ignore(numeric_limits<streamsize>::max(),'\n');
    if(mapsize < 1 || mapsize > 500){ in.close(); return false; }
    {
        string an; double ad = 0, am = 0, au = 0;
        if(in >> an >> ad >> am >> au){
            player.armorName = (an == "none" ? string("") : an);
            player.armorDef = ad; player.armorMax = am; player.armorDur = au;
        }
    }
    in.ignore(numeric_limits<streamsize>::max(),'\n');
    for(int l = 0;l < MAX_LAYER;l++){
        in >> layerSpawnX[l] >> layerSpawnY[l];
        layerReady[l] = false;
    }
    in.ignore(numeric_limits<streamsize>::max(),'\n');
    for(int l = 0;l < MAX_LAYER;l++){
        int okRows = 0;
        for(int i = 0;i < mapsize;i++){
            getline(in, mp[l][i]);
            if((int)mp[l][i].size() == mapsize) okRows++;
        }
        if(okRows == mapsize) layerReady[l] = true;
    }
    in.close();
    cout << "存档读取成功！" << MAX_LAYER << " 层地图已全部载入内存。" << endl;
    cout << "地图大小：" << mapsize << endl;
    cout << "所在层：第" << (curLayer+1) << "层 " << layerTitle(curLayer) << endl;
    cout << "当前位置：" << player.pos.x << "," << player.pos.y << ")" << endl;
    return true;
}
void drawBar(string label,double cur,double maxv,int width = 20){
    if(cur < 0) cur = 0;
    if(maxv <= 0) maxv = 1;
    int n = (int)(width*cur/maxv + 0.5);
    if(n > width) n = width;
    cout << label << " [";
    for(int i = 0;i < width;i++) cout << (i < n ? '#' : '-');
    cout << "] "<<RESET;
    printf("%.2f/%.2f\n",cur,maxv);
}
string num2(double v){
    char buf[32];
    snprintf(buf,sizeof(buf),"%.2f",v);
    return string(buf);
}
bool fightMonster(char type){
    double mobMax = hp(type);
    double mobHp  = mobMax;
    string msg = "";
    printf("你遇到了第%d层 %s 的 %c级怪, 它有%.2f点血\n",curLayer+1,layerTitle(curLayer).c_str(),type,mobHp);
    cout << "战斗开始! 每一回合按键选择你的行动..." << endl;
    this_thread::sleep_for(chrono::milliseconds(800));
    while(true){
        clear();
        cout << BOLD;
        cout << portalColor(curLayer) << "===== 第" << (curLayer+1) << "层 " << layerTitle(curLayer) << " =====" << RESET << endl;
        cout << BOLD << "========== 遭遇战 (" << type << "级怪) ==========" << RESET << endl;
        cout<<RED;
        drawBar("怪",mobHp,mobMax);
        cout<<GREEN;
        drawBar("我",player.hp,100.0);
        printf("我方攻击 %.2f  基础防御 %.2f%%  本层怪攻击倍率 x%.2f\n",
            player.damage,player.defence,layerDmgMul(curLayer));
        if(player.armorMax > 0){
            cout<<YELLOW;
            drawBar("盾",player.armorDur,player.armorMax);
            printf("盾甲: %s  当前护甲 %.2f%%\n",player.armorName.c_str(),player.armorDefense());
        }
        else cout << "盾甲: 无" << endl;
        if(player.can_die > 0) printf("身上还有 %d 个不死图腾\n",player.can_die);
        cout << "-------------------------------------------" << endl;
        cout << "A 或 空格  普通攻击" << endl;
        cout << "S         防御 (本回合不攻击, 受到伤害减少60%)" << endl;
        cout << "F         重击 (伤害x2.2, 70%命中, 失手会露出破绽)" << endl;
        cout << "Q         逃跑 (成功率随等级提高, 失败会被白打一下)" << endl;
        cout << "-------------------------------------------" << endl;
        if(msg != "") cout << MAGENTA << msg << RESET << endl;
        char k = get_ch();
        if('A' <= k && k <= 'Z') k += 32;
        double pd = 0;
        double dr = 1.0;
        if(k == 'a' || k == ' '){
            pd = player.damage*rdm(7,20)*1.0/10;
            msg = "你发起普通攻击, 对怪造成" + num2(pd) + "点伤害";
        }
        else if(k == 's'){
            dr = 0.4;
            msg = "你举盾防御, 本回合受到的伤害大幅降低";
        }
        else if(k == 'f'){
            if(rdm(1,10) <= 7){
                pd = player.damage*rdm(7,20)*1.0/10*2.2;
                msg = "重击命中! 对怪造成" + num2(pd) + "点伤害";
            }
            else{
                dr = 1.3;
                msg = "重击落空, 你露出破绽, 受到更多伤害";
            }
        }
        else if(k == 'q'){
            int rate = min(85, 40 + player.level*5);
            if(rdm(1,100) <= rate){
                cout << "逃跑成功!" << endl;
                return false;
            }
            dr = 1.0;
            msg = "逃跑失败! 怪物趁机攻击你";
        }
        else{
            msg = "无效操作, 请按 A / S / F / Q (空格等同普通攻击)";
            continue;
        }
        if(pd > 0) mobHp -= pd;
        if(mobHp <= 0){
            printf("怪物被击毙! 你的攻击造成%.2f点伤害\n",pd);
            this_thread::sleep_for(chrono::milliseconds(600));
            return true;
        }
        double totalDef = player.defence + player.armorDefense();
        double d = damage(type,totalDef)*dr;
        player.hp -= d;
        if(player.armorMax > 0 && player.armorDur > 0 && d > 0){
            player.armorDur -= 1;
            if(player.armorDur < 0) player.armorDur = 0;
            if(player.armorDur == 0) msg += " | 盾甲已损坏, 请尽快修理";
        }
        if(pd > 0) printf("你对怪造成了%.2f点伤害,怪对你造成了%.2f点伤害\n",pd,d);
        else       printf("你没有造成伤害,怪对你造成了%.2f点伤害\n",d);
        if(player.hp <= 0){
            if(player.can_die > 0){
                player.can_die--;
                player.hp = 1;
                msg = "不死图腾被消耗, 你死里逃生!";
            }
            else{
                cout << "你死了" << endl;
                this_thread::sleep_for(chrono::seconds(3));
                exit(0);
            }
        }
        else{
            msg += "  |  怪还剩" + num2(mobHp) + "点血";
        }
        this_thread::sleep_for(chrono::milliseconds(400));
    }
}
int main(){
    system("chcp 936 > nul");
    char charactor = ' ';
    player.hp = 100.0;
    int mapsize;
    cout<<"是否导入存档?(Y:yes/N:no)"<<endl;
    char a;
    cin>>a;
    if(a == 'N'){
        cout<<"输入地图大小(10-500, 将一次性生成10层)"<<endl;
        cin>>mapsize;
        cout<<"游戏准备中... 正在预生成10层地图..."<<endl;
        mapsize = max(10, min(mapsize, 500));
        curLayer = 0;
        generateAllLayers(mapsize);
        player.pos.x = layerSpawnX[curLayer];
        player.pos.y = layerSpawnY[curLayer];
    }
    else if(a == 'Y'){
        if(loadGame(mapsize)){
            for(int l = 0;l < MAX_LAYER;l++) if(!layerReady[l]) spawn_world(mapsize, l);
            player.pos.x = max(min(player.pos.x,mapsize-1),0);
            player.pos.y = max(min(player.pos.y,mapsize-1),0);
        }
        else{
            cout << "找不到存档文件或存档不可读, 将生成新地图。" << endl;
            cout<<"输入地图大小(10-500, 将一次性生成10层)"<<endl;
            cin>>mapsize;
            mapsize = max(10, min(mapsize, 500));
            curLayer = 0;
            generateAllLayers(mapsize);
            player.pos.x = layerSpawnX[curLayer];
            player.pos.y = layerSpawnY[curLayer];
        }
    }
    else {cout<<"输入无效";return 0;}
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cout << "游戏开始!W/A/S/D移动,P查看状态,Q存档退出,r回城" << endl;
    for(int i = max(0,player.pos.x-10);i<min(player.pos.x+10,mapsize);i++){
        for(int j = max(0,player.pos.y-10);j<min(player.pos.y+10,mapsize);j++){
            if(i == player.pos.x&& j == player.pos.y)cout<<BOLD<<GREEN<<"@"<<RESET<<" ";
            else if(mp[curLayer][i][j] == '$')cout<<YELLOW<<"$"<<RESET<<" ";
            else cout<<mp[curLayer][i][j]<<" ";
        }
        cout<<endl;
    }
    clear();
    while(1){
        while(1){
            cout << portalColor(curLayer) << "======== 当前: 第" << (curLayer+1) << "层 " << layerTitle(curLayer)
                 << " | 怪血量x" << layerHpMul(curLayer) << " 怪攻击x" << layerDmgMul(curLayer)
                 << " 奖励x" << layerRewardMul(curLayer) << " ========" << RESET << endl;
            for(int i = max(0,player.pos.x-10);i<min(player.pos.x+10,mapsize);i++){
                for(int j = max(0,player.pos.y-10);j<min(player.pos.y+10,mapsize);j++){
                    if(i == player.pos.x&& j == player.pos.y)cout<<BOLD<<GREEN<<"@"<<RESET<<" ";
                    else if(mp[curLayer][i][j] == '$')cout<<YELLOW<<"$"<<RESET<<" ";
                    else cout<<mp[curLayer][i][j]<<" ";
                }
                cout<<endl;
            }
            int bx = player.pos.x, by = player.pos.y;
            char op;
            op = get_ch();
            if('A'<=op&&op<='Z')op+=32;
            if(op == 'w')player.pos.x--;
            else if(op == 'a')player.pos.y--;
            else if(op == 's')player.pos.x++;
            else if(op == 'd')player.pos.y++;
            clear();
            if(op == 'p'){
                printf("玩家信息:\n");
                printf("金钱：%d\n",player.money);
                printf("经验：%d级\n",player.level);
                printf("防御：%.2f",player.defence);cout<<"%"<<endl;
                printf("攻击%.2f\n",player.damage);
                printf("目前每步恢复%.2f点血量\n",player.hr);
                printf("所在层数：第%d层 ", curLayer+1);
                cout << portalColor(curLayer) << layerTitle(curLayer) << RESET << endl;
                printf("已解锁层数：%d 层\n", unlockedLayer()+1);
                if(player.armorMax > 0)
                    printf("盾甲：%s  耐久%.2f/%.2f  护甲%.2f%%\n",
                        player.armorName.c_str(),player.armorDur,player.armorMax,player.armorDefense());
                else
                    printf("盾甲：无\n");
            }
            else if(op == 'q'){
                cout<<"是否结束游戏?  Y是N否"<<endl;
                char choose;
                cin>>choose;
                if(choose == 'Y'){
                    saveGame(mapsize);
                    cout << "存档已保存(含全部" << MAX_LAYER << "层地图)，游戏结束。" << endl;
                    return 0;
                }
            }
            player.pos.x = max(min(player.pos.x,mapsize-1),0);
            player.pos.y = max(min(player.pos.y,mapsize-1),0);
            if(mp[curLayer][player.pos.x][player.pos.y] == '$'){
                int tmp = rdm(0,11);
                player.money+=chest[tmp];
                player.xp+=chest[tmp]/3*2;
                printf("宝箱奖励：金币%d枚,",chest[tmp]);
                printf("经验%d点 ",chest[tmp]/3*2);
                printf("目前金币有%d枚\n",player.money);
                mp[curLayer][player.pos.x][player.pos.y] = ' ';
            }
            else if(('A'<=mp[curLayer][player.pos.x][player.pos.y]&&mp[curLayer][player.pos.x][player.pos.y]<='E')||mp[curLayer][player.pos.x][player.pos.y] == 'S'){
                char type = mp[curLayer][player.pos.x][player.pos.y];
                if(fightMonster(type)){
                    reward(type);
                    mp[curLayer][player.pos.x][player.pos.y] = ' ';
                }
                else{
                    player.pos.x = bx;
                    player.pos.y = by;
                    cout << YELLOW << "你成功逃跑了! 该怪物仍留在原地。" << RESET << endl;
                    this_thread::sleep_for(chrono::milliseconds(600));
                }
            }
            else if(op == 'r'){
                break;
            }
            player.hp = min(player.hp+player.hr,100.0);
            printf("你还剩%d点血\n",(int)player.hp);
            int cnt = player.level+1;
            while(player.xp>=cnt){
                player.level++;
                cnt++;
                player.xp-=cnt;
                player.damage+=0.5;
                player.defence+=0.5;
                player.hr+=0.2;
                cout<<"成功升级!增加0.5点伤害,%0.5防御,0.2生命恢复速度\n";
                if(player.level == (unlockedLayer()+1)*LAYER_GAP && unlockedLayer() < MAX_LAYER - 1)
                    cout << BOLD << MAGENTA << "等级提升! 主城出现了新的传送门, 回城(r)即可查看。" << RESET << endl;
            }
            if(player.hp<=0){
                cout<<"你死了"<<endl;
                return 0;
            }

        }
        int cx = 1, cy = 1;
        while(1){
            clear();
            buildCity();
            drawCity(cx, cy);
            drawCityTips();
            char city_op = get_ch();
            if('A' <= city_op && city_op <= 'Z') city_op += 32;
            if(city_op == 'w' && cx > 0) cx--;
            else if(city_op == 'a' && cy > 0) cy--;
            else if(city_op == 's' && cx < 9) cx++;
            else if(city_op == 'd' && cy < 49) cy++;
            if(main_city[cx][cy] == '#'){
                if(city_op == 'w') cx++;
                else if(city_op == 'a') cy++;
                else if(city_op == 's') cx--;
                else if(city_op == 'd') cy--;
            }
            if(main_city[cx][cy] == 'S') {
                openShop();
            }
            if(isPortalChar(main_city[cx][cy])){
                int nl = charToLayer(main_city[cx][cy]);
                if(nl <= unlockedLayer()){
                    curLayer = nl;
                    if(!layerReady[curLayer]) spawn_world(mapsize, curLayer);
                    clear();
                    cout << portalColor(curLayer) << "你踩入了传送门: 第" << (curLayer+1)
                         << "层 " << layerTitle(curLayer) << RESET << endl;
                    printf("本层怪物血量 x%.2f, 怪物攻击 x%.2f, 经验与金币奖励 x%.2f\n",
                        layerHpMul(curLayer), layerDmgMul(curLayer), layerRewardMul(curLayer));
                    cout << "本层地图开局已预生成, 直接切换(本层残留的怪与宝箱保持原样)。" << endl;
                    player.pos.x = layerSpawnX[curLayer];
                    player.pos.y = layerSpawnY[curLayer];
                    this_thread::sleep_for(chrono::milliseconds(900));
                    break;
                }
            }
        }
        clear();
    }
    return 0;
}
