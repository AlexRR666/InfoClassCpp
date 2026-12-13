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
#define endl '\n'
#define RESET   "\033[0m"
#define BOLD    "\033[1m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"
const int MAX_LAYER = 10;
string mp[MAX_LAYER][509];
int   layerSpawnX[MAX_LAYER];
int   layerSpawnY[MAX_LAYER];
bool  layerReady[MAX_LAYER] = {};
const int hp_e[6] = {5,10,22,35,50,65};
const double damage_x[6] = {1,3,5,7,11,15};
const int add_xp[6] = {1,2,4,8,16,32};
const int add_money[6] = {5,10,15,25,35,50};
const int chest[12] = {5,5,5,5,6,6,6,7,7,8,8,9};
const int LAYER_GAP = 10;        // 每提升多少级解锁下一层传送门
int curLayer = 0;              // 当前所在层(0 代表第1层)
const int REPAIR_UNIT = 3;       // 修理盔甲: 每点耐久单价
const int SKIN_PRICE = 100;      // 切换皮肤费用
struct WeaponDef { 
    string name; 
    int price; 
    double atk; 
    string trait; 
    string tdesc; 
    double tvar; 
};
const WeaponDef weaponDefs[7] = {
    {"木剑",     60,  0, "none",      "新手木剑, 没有特殊效果", 0},
    {"铁剑",    250,  3, "none",      "朴实无华的近战武器", 0},
    {"双匕",    520,  2, "crit",      "30%几率造成双倍暴击", 30},
    {"嗜血镰",  760,  4, "lifesteal", "命中时吸取伤害的35%作为生命", 35},
    {"连珠弩",  980,  3, "double",    "30%几率一次命中两回", 30},
    {"裂地锤", 1400,  8, "heavy",     "命中伤害x1.6, 但有25%落空", 25},
    {"守护者之戟",1800,6, "parry",     "30%几率格挡, 本回合受伤减半", 30},
};
const int WEAPON_CNT = 7;
struct ArmorDef { 
    string name; 
    int price; 
    double def; 
    int dur; 
};
const ArmorDef armorDefs[6] = {
    {"布甲",     150,  2, 30},
    {"镶钉甲",   320,  4, 50},
    {"铁甲",     500,  6, 70},
    {"精钢铠",   850,  9, 100},
    {"龙鳞甲",  1500, 13, 150},
    {"圣辉重铠",2400, 18, 200},
};
const int ARMOR_CNT = 6;
struct SkinDef { 
    string name; 
    char glyph; 
    string color; 
    string desc; };
const SkinDef skinDefs[5] = {
    {"绿林行者", '@', GREEN,   "默认造型"},
    {"蓝焰骑士", '@', BLUE,    "同样的人, 一身蓝焰"},
    {"赤红斗士", '@', RED,     "怒发冲冠, 赤色战意"},
    {"紫电术士", 'X', MAGENTA, "以 X 标记的紫电法师"},
    {"金辉王者", '+', YELLOW,  "以 + 标记的金色王者"},
};
const int SKIN_CNT = 5;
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
struct ArmorInv{ 
    int def; 
    double dur; 
};   // def=armorDefs 下标, dur=当前耐久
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
    bool autoFight;
    int skin;                 // 当前皮肤下标
    int bagCap;               // 背包容量上限
    vector<int> weapons;      // 已拥有的武器(weaponDefs 下标), 数组位置即"槽位"
    int curWeapon;            // 装备中的武器槽位, -1=徒手
    vector<ArmorInv> armors;  // 已拥有的护甲实例
    int curArmor;             // 装备中的护甲槽位, -1=无甲
    vector<int> effects;
    Player() : hp(100.0), level(0), money(0), xp(0), damage(1), defence(0), hr(1), can_die(0),autoFight(false), skin(0), bagCap(6), curWeapon(-1), curArmor(-1) {}
    int bagUsed(){ 
        return (int)weapons.size() + (int)armors.size(); 
    }
    bool bagFull(){ 
        return bagUsed() >= bagCap; 
    }
    const WeaponDef& curW(){
        static WeaponDef fist{"徒手", 0, 0, "none", "", 0};
        if(curWeapon < 0 || curWeapon >= (int)weapons.size()) return fist;
        return weaponDefs[weapons[curWeapon]];
    }
    double armorDefense(){
        if(curArmor < 0 || curArmor >= (int)armors.size()) return 0;
        ArmorInv &a = armors[curArmor];
        double maxd = armorDefs[a.def].dur;
        if(maxd <= 0 || a.dur <= 0) return 0;
        return armorDefs[a.def].def * (a.dur / maxd);
    }
};
Player player;

int rdm(int start,int end){ 
    uniform_int_distribution<int> dis_int(start, end); 
    return dis_int(gen); 
}
//===== 多层系统 =====
string layerTitle(int l){
    static const string names[MAX_LAYER] = {
        "翠影平原","幽暗洞窟","熔火深渊","霜泣冰原","雷泽废墟",
        "血色王座","虚空尽头","星辰之海","混沌回廊","永夜王城" };
    if(l<0)l=0; 
    if(l>=MAX_LAYER)l=MAX_LAYER-1; 
    return names[l];
}
string portalColor(int l){
    static const string colors[MAX_LAYER] = {
        GREEN,CYAN,BLUE,MAGENTA,YELLOW,RED,BOLD RED,BOLD GREEN,BOLD CYAN,BOLD MAGENTA };
    if(l<0)l=0; 
    if(l>=MAX_LAYER)l=MAX_LAYER-1; 
    return colors[l];
}
char layerChar(int l){ 
    return (l==9)?'0':char('1'+l); 
}
bool isPortalChar(char c){ 
    return c=='0' || (c>='1'&&c<='9'); 
}
int  charToLayer(char c){ 
    return (c=='0')?9:int(c-'1'); 
}
double layerHpMul(int l){ 
    return 1.0 + 0.75*l; 
}
double layerDmgMul(int l){ 
    return 1.0 + 0.55*l; 
}
double layerRewardMul(int l){ 
    return 1.0 + 0.70*l; 
}
int unlockedLayer(){ 
    return min(MAX_LAYER-1, player.level / LAYER_GAP); 
}
// 主城底版: '#'墙 'S'商店 'B'背包 'X'分解区
const string CITY_BASE[10] = {
    "##################################################",
    "#                                                #",
    "#            S        B        X                 #",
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
    for(int i=0;i<10;i++) main_city[i]=CITY_BASE[i];
    int up=unlockedLayer();
    for(int l=0;l<=up && l<MAX_LAYER;l++){
        int col=4+l*4; if(col>48)break;
        main_city[6][col]=layerChar(l);
    }
}
void printPlayer(){ 
    cout << BOLD << skinDefs[player.skin].color << skinDefs[player.skin].glyph << RESET; 
}
void drawCity(int cx,int cy){
    for(int i=max(0,cx-10); i<min(cx+10,10); i++){
        for(int j=max(0,cy-10); j<min(cy+10,50); j++){
            if(i==cx && j==cy){ 
                printPlayer(); 
                cout<<" "; 
            }
            else if(isPortalChar(main_city[i][j])){ 
                int l=charToLayer(main_city[i][j]); 
                cout<<portalColor(l)<<main_city[i][j]<<RESET<<" "; 
            }
            else cout<<main_city[i][j]<<" ";
        }
        cout<<endl;
    }
}
void drawCityTips(){
    cout << "--- 主城: S商店  B背包/换装/扩容  X分解区  数字=传送门 ---" << endl;
    cout << "W/A/S/D 移动   P 查看状态" << endl;
    cout << "已开启的传送门 (每提升" << LAYER_GAP << "级解锁下一层):" << endl;
    for(int l=0;l<=unlockedLayer();l++){
        printf("  "); cout<<portalColor(l)<<layerChar(l)<<RESET<<" ";
        printf("第%d层 %-4s 怪血量x%.2f 怪攻击x%.2f 奖励x%.2f\n", l+1, layerTitle(l).c_str(), layerHpMul(l), layerDmgMul(l), layerRewardMul(l));
    }
    if(unlockedLayer() < MAX_LAYER-1) printf("升到 %d 级可开启下一层传送门。\n", (unlockedLayer()+1)*LAYER_GAP);
    else cout << "全部传送门均已开启!" << endl;
}

//===== 商店 =====
struct ShopItem { 
    string name; 
    int price; 
    string desc; 
    string kind; 
    int idx; 
    double val; 
};
vector<ShopItem> buildShop(){
    vector<ShopItem> s;
    s.push_back({"小血瓶",50,"立即恢复30点生命","hp",0,30});
    s.push_back({"大血瓶",125,"立即恢复80点生命","hp",0,80});
    s.push_back({"瞬间生命恢复",500,"生命值完全恢复","hp",0,999});
    s.push_back({"护体符",300,"永久增加3%防御","defence",0,3});
    s.push_back({"再生戒指",300,"每步多恢复0.5血","hr",0,0.5});
    s.push_back({"不死图腾",750,"死亡时救你一命","can_die",0,1});
    s.push_back({"修理盔甲",0,"恢复当前盔甲耐久,每点3金","repair",0,REPAIR_UNIT});
    s.push_back({"自动打怪",250,"解锁自动战斗: 战斗可选自动,只用普攻","auto",0,1});
    for(int i=0;i<SKIN_CNT;i++)
        s.push_back({"皮肤:"+skinDefs[i].name, i==0?0:SKIN_PRICE, skinDefs[i].desc, "skin", i, 0});
    for(int i=0;i<WEAPON_CNT;i++){
        char d[128]; snprintf(d,sizeof(d),"攻击+%.0f | %s", weaponDefs[i].atk, weaponDefs[i].tdesc.c_str());
        s.push_back({weaponDefs[i].name, weaponDefs[i].price, d, "weapon", i, weaponDefs[i].atk});
    }
    for(int i=0;i<ARMOR_CNT;i++){
        char d[128]; snprintf(d,sizeof(d),"防御+%.0f%% 耐久%d", armorDefs[i].def, armorDefs[i].dur);
        s.push_back({"护甲:"+armorDefs[i].name, armorDefs[i].price, d, "armor", i, armorDefs[i].def});
    }
    return s;
}
// 玩家是否已拥有某武器
bool ownsWeapon(int wi){ 
    for(size_t k=0;k<player.weapons.size();k++)
    if(player.weapons[k]==wi) return true; 
    return false; 
}
bool ownsSkin(int si){
    return player.skin==si;
}
void openShop(){
    const vector<ShopItem> shopItems = buildShop();
    clear();
    int selected=0;
    while(true){
        cout << BOLD << CYAN << "====== 商店 ======" << RESET << endl;
        cout << YELLOW << "当前金币: " << player.money << RESET;
        cout << "   背包: " << player.bagUsed() << "/" << player.bagCap << " (按 B 回背包管理)" << endl;
        cout << "------------------------" << endl;
        for(int i=max(0,selected-6); i<min((int)shopItems.size(),selected+6); i++){
            const ShopItem& it=shopItems[i];
            if(i==selected) cout<<BOLD<<"> "; else cout<<"  ";
            string tag="";
            if(it.kind=="weapon" && ownsWeapon(it.idx)) tag=string(MAGENTA)+"[已拥有]"+string(RESET);
            if(it.kind=="skin" && ownsSkin(it.idx)) tag=string(MAGENTA)+"[使用中]"+string(RESET);
            cout<<GREEN<<it.name<<RESET<<" ("<<YELLOW<<it.price<<"G"<<RESET<<") "<<tag<<endl;
            printf("    %s\n", it.desc.c_str());
        }
        cout << "------------------------" << endl;
        cout << "W/S 上下选中, E 确认, Q 退出" << endl;
        char op=get_ch();
        if(op=='q'||op=='Q') break;
        if(op=='w'||op=='W') selected=max(0,selected-1);
        else if(op=='s'||op=='S') selected=min((int)shopItems.size()-1,selected+1);
        else if(op=='e'||op=='E'){
            const ShopItem& item=shopItems[selected];
            if(item.kind=="auto" && player.autoFight){ 
                cout<<CYAN<<"你已拥有自动打怪, 无需重复购买!"<<RESET<<endl; 
                this_thread::sleep_for(chrono::milliseconds(600)); 
                clear(); 
                continue; 
            }
            if(item.kind=="weapon" && ownsWeapon(item.idx)){
                cout<<MAGENTA<<"同种武器只能买一把, 你已拥有该武器!"<<RESET<<endl; 
                this_thread::sleep_for(chrono::milliseconds(700)); 
                clear(); 
                continue; 
            }
            if((item.kind=="weapon"||item.kind=="armor") && player.bagFull()){
                cout<<RED<<"背包已满! 请到背包(B)扩容或分解(X)闲置装备。"<<RESET<<endl;
                this_thread::sleep_for(chrono::milliseconds(700)); 
                clear(); 
                continue;
            }
            if(item.kind=="skin" && ownsSkin(item.idx)){
                cout<<CYAN<<"你正在使用该皮肤。"<<RESET<<endl; 
                this_thread::sleep_for(chrono::milliseconds(500)); 
                clear(); 
                continue; 
            }
            if(player.money >= item.price){
                player.money -= item.price;
                if(item.kind=="hp"){ 
                    if(item.val>100) player.hp=100.0; 
                    else player.hp=min(player.hp+item.val,100.0); 
                }
                else if(item.kind=="defence"){ 
                    player.defence += item.val; 
                }
                else if(item.kind=="hr"){ 
                    player.hr += item.val; 
                }
                else if(item.kind=="can_die"){ 
                    player.can_die += (int)item.val; 
                }
                else if(item.kind=="auto"){ 
                    player.autoFight=true; 
                    cout<<GREEN<<"自动打怪已解锁! 以后每场战斗开始都会问你是否自动。"<<RESET<<endl; 
                }
                else if(item.kind=="skin"){ 
                    player.skin=item.idx; 
                    printf("已切换皮肤: %s  现在你在地图上是 %c\n", skinDefs[item.idx].name.c_str(), skinDefs[item.idx].glyph); 
                    this_thread::sleep_for(chrono::milliseconds(700)); 
                    clear(); 
                    continue; 
                }
                else if(item.kind=="weapon"){
                    player.weapons.push_back(item.idx);
                    if(player.curWeapon<0) player.curWeapon=(int)player.weapons.size()-1;
                    printf("购入%s放入背包(攻击+%.0f, %s)。战斗时可按数字键切换。\n",
                        weaponDefs[item.idx].name.c_str(), weaponDefs[item.idx].atk, weaponDefs[item.idx].tdesc.c_str());
                }
                else if(item.kind=="armor"){
                    ArmorInv a; a.def=item.idx; a.dur=armorDefs[item.idx].dur; player.armors.push_back(a);
                    if(player.curArmor<0) player.curArmor=(int)player.armors.size()-1;
                    printf("购入%s放入背包(防御+%.0f%%, 耐久%d)。可在背包(B)选择穿戴。\n",
                        armorDefs[item.idx].name.c_str(), armorDefs[item.idx].def, armorDefs[item.idx].dur);
                }
                else if(item.kind=="repair"){
                    if(player.curArmor<0 || player.curArmor>=(int)player.armors.size()){ cout<<RED<<"你没有穿戴盔甲, 无需修理!"<<RESET<<endl; this_thread::sleep_for(chrono::milliseconds(500)); clear(); continue; }
                    ArmorInv&a=player.armors[player.curArmor]; double maxd=armorDefs[a.def].dur;
                    if(a.dur>=maxd){ cout<<"盔甲耐久已满, 无需修理!"<<endl; this_thread::sleep_for(chrono::milliseconds(500)); clear(); continue; }
                    int need=(int)(maxd-a.dur+0.999); int cost=(int)(need*REPAIR_UNIT+0.999);
                    if(player.money<cost){ cout<<RED; printf("修理需要%d金币, 你只有%d金币!\n",cost,player.money); cout<<RESET; this_thread::sleep_for(chrono::milliseconds(600)); clear(); continue; }
                    player.money-=cost; a.dur=maxd; printf("修理完成! 花费%d金币, %s耐久恢复至%.0f/%.0f\n",cost,armorDefs[a.def].name.c_str(),a.dur,maxd);
                    this_thread::sleep_for(chrono::milliseconds(700)); clear(); continue;
                }
                cout << GREEN << "购买成功!" << RESET << endl;
                this_thread::sleep_for(chrono::milliseconds(600));
            }
            else{ cout<<RED<<"金币不足!"<<RESET<<endl; this_thread::sleep_for(chrono::milliseconds(600)); }
        }
        clear();
    }
}

//===== 背包 / 换装 / 扩容 =====
int upgradeCostSafe(){ return player.bagCap * 30; }
void openBag(){
    clear();
    while(true){
        cout << BOLD << CYAN << "====== 背包 ("<<player.bagUsed()<<"/"<<player.bagCap<<") ======" << RESET << endl;
        cout << YELLOW << "金币: " << player.money << RESET << endl;
        const WeaponDef &cw = player.curW();
        printf("当前武器: %s 当前护甲: %s\n", cw.name.c_str(),
               player.curArmor>=0 && player.curArmor<(int)player.armors.size() ? armorDefs[player.armors[player.curArmor].def].name.c_str() : "无");
        cout << "---------------- 物品 (数字键=装备) ----------------" << endl;
        int n=0;
        if(player.weapons.empty()) cout << "  (无武器)" << endl;
        for(size_t k=0;k<player.weapons.size();k++){ 
            const WeaponDef&w=weaponDefs[player.weapons[k]]; 
            n++;
            cout << "  " << n << ") " << GREEN << w.name << RESET << " 攻+" << w.atk << "  " << w.tdesc;
            if((int)k==player.curWeapon) 
                cout << BOLD << MAGENTA << "  <<装备中" << RESET; 
            cout << endl; }
        for(size_t k=0;k<player.armors.size();k++){ 
            const ArmorDef&a=armorDefs[player.armors[k].def];
            n++;
            cout << "  " << n << ") " << CYAN << "护甲·" << a.name << RESET << " 防+" << a.def << "%  耐久"<< (int)player.armors[k].dur << "/" << a.dur;
            if((int)k==player.curArmor) cout << BOLD << MAGENTA << "  <<穿戴中" << RESET; 
            cout << endl; 
        }
        if(n==0) cout << "  背包是空的, 去商店(S)买点武器护甲吧。" << endl;
        cout << "--------------------------------------------------" << endl;
        printf("U 扩容背包 (+2格, 花费%d金)\n", upgradeCostSafe());
        cout << "Q 退出" << endl;
        char op=get_ch(); if('A'<=op&&op<='Z') op+=32;
        if(op=='q') break;
        else if(op=='u'){
            int cost=upgradeCostSafe();
            if(player.money<cost){ cout<<RED<<"金币不足, 扩容需要"<<cost<<"金!"<<RESET<<endl; 
                this_thread::sleep_for(chrono::milliseconds(700)); 
                clear(); 
                continue; 
            }
            player.money-=cost; player.bagCap+=2; 
            printf("背包扩容至 %d 格, 花费%d金。\n", player.bagCap, cost);
            this_thread::sleep_for(chrono::milliseconds(700)); 
            clear(); 
            continue;
        }
        else if(op>='1'&&op<='9'){
            int pick=op-'1'; int tot=player.weapons.size()+player.armors.size();
            if(pick>=tot){ 
                cout<<RED<<"没有这个编号的物品!"<<RESET<<endl; 
                this_thread::sleep_for(chrono::milliseconds(600)); 
                clear(); 
                continue;
            }
            int wcnt=(int)player.weapons.size();
            if(pick<wcnt){ 
                player.curWeapon=pick; 
                printf("已装备 %s, 战斗普攻将带上 +%d 攻击与特性。\n", weaponDefs[player.weapons[pick]].name.c_str(), (int)weaponDefs[player.weapons[pick]].atk); 
            }
            else { 
                int ai=pick-wcnt; 
                player.curArmor=ai; 
                printf("已穿戴 %s (防御+%.0f%%, 耐久%d)。\n", armorDefs[player.armors[ai].def].name.c_str(), armorDefs[player.armors[ai].def].def, (int)player.armors[ai].dur); 
            }
            this_thread::sleep_for(chrono::milliseconds(800)); 
            clear();
        }
    }
}
//===== 分解区 =====
void openForge(){
    clear();
    while(true){
        cout << BOLD << RED << "====== 分解区 (在城里走到 X) ======" << RESET << endl;
        cout << YELLOW << "金币: " << player.money << RESET << "  背包: "<<player.bagUsed()<<"/"<<player.bagCap<<endl;
        cout << "把不用的武器/护甲分解成金币。数字键=分解, 分解后若正装备会自动卸下。" << endl;
        cout << "--------------------------------" << endl;
        int n=0;
        for(size_t k=0;k<player.weapons.size();k++){ 
            const WeaponDef&w=weaponDefs[player.weapons[k]]; 
            n++; 
            int gv=w.price/2;
            cout<<"  "<<n<<") 武器 "<<w.name<<"  可分解得 "<<gv<<"G"; 
            if((int)k==player.curWeapon)cout<<"  <<装备中"; cout<<endl; 
        }
        for(size_t k=0;k<player.armors.size();k++){ 
            const ArmorDef&a=armorDefs[player.armors[k].def]; 
            n++;
            int gv=(int)(a.price*0.5*(player.armors[k].dur/(double)a.dur));
            cout<<"  "<<n<<") 护甲 "<<a.name<<"  耐久"<<(int)player.armors[k].dur<<"/"<<a.dur<<"  可分解得 "<<gv<<"G"; 
            if((int)k==player.curArmor)cout<<"  <<穿戴中"; 
            cout<<endl; 
        }
        if(n==0){ cout << "  没有可分解的物品。" << endl; }
        cout << "--------------------------------" << endl;
        cout << "数字键分解, Q 退出" << endl;
        char op=get_ch(); if('A'<=op&&op<='Z')op+=32;
        if(op=='q') break;
        else if(op>='1'&&op<='9'){
            int pick=op-'1'; 
            int wcnt=(int)player.weapons.size(); 
            int tot=wcnt+(int)player.armors.size();
            if(pick>=tot){ cout<<RED<<"没有这个编号!"<<RESET<<endl; this_thread::sleep_for(chrono::milliseconds(600)); clear(); continue; }
            if(pick<wcnt){
                int gi=player.weapons[pick]; 
                int gv=weaponDefs[gi].price/2;
                player.weapons.erase(player.weapons.begin()+pick);
                if(player.curWeapon==pick) player.curWeapon=(player.weapons.empty()?-1:0);
                else if(player.curWeapon>pick) player.curWeapon--;
                player.money+=gv; printf("分解 %s, 获得 %d 金币。\n", weaponDefs[gi].name.c_str(), gv);
            } else {
                int ai=pick-wcnt; 
                int gv=(int)(armorDefs[player.armors[ai].def].price*0.5*(player.armors[ai].dur/(double)armorDefs[player.armors[ai].def].dur));
                int gi=player.armors[ai].def; player.armors.erase(player.armors.begin()+ai);
                if(player.curArmor==ai) player.curArmor=(player.armors.empty()?-1:0);
                else if(player.curArmor>ai) player.curArmor--;
                player.money+=gv; printf("分解 %s, 获得 %d 金币。\n", armorDefs[gi].name.c_str(), gv);
            }
            this_thread::sleep_for(chrono::milliseconds(800)); clear();
        }
    }
}
//奖励/伤害/血量 (按层放大)
void reward(char type){
    static int a[]={1,1,1,1,1,2}; int tmp=a[rdm(0,5)]; int gx,gm;
    if('A'<=type&&'E'>=type){ 
        gx=add_xp['E'-type]*tmp; 
        gm=add_money['E'-type]*tmp; 
    }
    else { 
        gx=add_xp[5]*tmp; 
        gm=add_money[5]*tmp; 
    }
    double mul=layerRewardMul(curLayer); 
    gx=(int)(gx*mul); 
    gm=(int)(gm*mul);
    player.xp+=gx; player.money+=gm;
    printf("战斗胜利！获得 %d 经验, %d 金币 (第%d层奖励加成 x%.2f)\n", gx, gm, curLayer+1, mul);
}
double damage(char type,double defence){
    double tmp=rdm(7,13)*1.0/10; double base;
    if('A'<=type&&'E'>=type) base=damage_x['E'-type]*tmp*(1.0-defence/100.0);
    else base=damage_x[5]*tmp*(1.0-defence/100.0);
    return base*layerDmgMul(curLayer);
}
double hpof(char type){
    double tmp=rdm(10,12)*1.0/10; double base;
    if('A'<=type&&'E'>=type) base=hp_e['E'-type]*tmp; else base=hp_e[5]*tmp;
    return base*layerHpMul(curLayer);
}
void spawn_world(int size=100,int layer=0){
    if(layer<0)layer=0; if(layer>=MAX_LAYER)layer=MAX_LAYER-1; if(size>500)size=500;
    int shift=min(layer*3,12), strongShift=min(layer,3);
    for(int i=0;i<size;i++){ mp[layer][i].clear();
        for(int j=0;j<size;j++){ int seed=rdm(1,100);
            if(seed<15)mp[layer][i]+='$'; 
            else if(seed<30-shift)mp[layer][i]+=' ';
            else if(seed<60-shift)mp[layer][i]+='E'; 
            else if(seed<75)mp[layer][i]+='D';
            else if(seed<85)mp[layer][i]+='C'; 
            else if(seed<93)mp[layer][i]+='B';
            else if(seed<98-strongShift)mp[layer][i]+='A'; 
            else mp[layer][i]+='S'; 
        } 
    }
    char sp='*'; int ridx,tryt=0;
    while(sp!=' '){ 
        tryt++; 
        if(tryt>=500000){ 
            mp[layer][0][0]=' '; 
            layerSpawnX[layer]=0; 
            layerSpawnY[layer]=0; 
            break; 
        }
        ridx=rdm(0,size*size-1); 
        sp=mp[layer][ridx/size][ridx%size]; 
        layerSpawnX[layer]=ridx/size; 
        layerSpawnY[layer]=ridx%size; 
    }
    layerReady[layer]=true;
    printf("第%-2d层 %-4s 地图生成完毕 (%d x %d, 出生点 %d,%d)\n", layer+1, layerTitle(layer).c_str(), size,size,layerSpawnX[layer],layerSpawnY[layer]);
}
void generateAllLayers(int size){ if(size>500)size=500; if(size<10)size=10;
    printf("正在预生成全部 %d 层地图, 请稍候...\n", MAX_LAYER);
    for(int l=0;l<MAX_LAYER;l++) spawn_world(size,l);
    printf("全部 %d 层地图已生成并常驻内存, 进传送门无需再生成。\n", MAX_LAYER); }

//===== 存档 V5 =====
void saveGame(int mapsize){
    ofstream out("save.txt");
    out << "V5" << "\n";
    out << mapsize << "\n";
    out << player.level << " " << player.xp << "\n";
    out << player.money << "\n";
    out << player.defence << " " << player.damage << "\n";
    out << player.pos.x << " " << player.pos.y << "\n";
    out << player.hr << "\n";
    out << curLayer << "\n";
    out << (player.autoFight?1:0) << "\n";
    out << player.skin << " " << player.bagCap << " " << player.curWeapon << " " << player.curArmor << "\n";
    out << player.can_die << "\n";
    out << player.weapons.size(); for(size_t k=0;k<player.weapons.size();k++) out << " " << player.weapons[k]; out << "\n";
    out << player.armors.size(); for(size_t k=0;k<player.armors.size();k++) out << " " << player.armors[k].def << " " << player.armors[k].dur; out << "\n";
    for(int l=0;l<MAX_LAYER;l++) out << layerSpawnX[l] << " " << layerSpawnY[l] << "\n";
    for(int l=0;l<MAX_LAYER;l++) for(int i=0;i<mapsize;i++) out << mp[l][i] << "\n";
    out.close();
}
bool loadOldSave(int &mapsize){
    ifstream in("save.txt"); if(!in) return false; int sl=0;
    in >> mapsize; 
    in >> player.level >> player.xp; in >> player.money; 
    in >> player.defence >> player.damage;
    in >> player.pos.x >> player.pos.y; in >> player.hr; 
    in.ignore(numeric_limits<streamsize>::max(),'\n');
    if(mapsize<1||mapsize>500){ 
        in.close(); 
        return false; 
    }
    string one[509]; 
    for(int i=0;i<mapsize;i++) getline(in,one[i]);
    in >> sl; in.close(); 
    if(sl<0||sl>=MAX_LAYER) sl=0; 
    curLayer=sl;
    for(int i=0;i<mapsize;i++) mp[sl][i]=one[i];
    layerReady[sl]=true; layerSpawnX[sl]=player.pos.x; 
    layerSpawnY[sl]=player.pos.y;
    cout << "(检测到旧版单层存档, 已按第"<<(sl+1)<<"层读入, 其余层将补生成; 武器/护甲/皮肤为默认)" << endl;
    return true;
}
bool loadGame(int &mapsize){
    ifstream in("save.txt"); if(!in) return false;
    string ver; in >> ver;
    if(ver=="V3"||ver=="V4"){ // 旧版: 读取公共头部后放弃背包(用默认), 地图补生成
        in >> mapsize; 
        in >> player.level >> player.xp; in >> player.money; in >> player.defence >> player.damage;
        in >> player.pos.x >> player.pos.y; 
        in >> player.hr; in >> curLayer;
        if(curLayer<0||curLayer>=MAX_LAYER) curLayer=0;
        int af=0; 
        if(ver=="V4" && (in>>af)) player.autoFight=(af!=0);
        in.close();
        if(mapsize<1||mapsize>500) mapsize=100;
        cout << "(检测到旧版存档 V4/V3, 已载入基础属性与所在层; 武器/护甲/皮肤按默认重置)" << endl;
        return false; // 交给调用方补生成地图
    }
    if(ver!="V5"){ 
        in.close(); 
        return loadOldSave(mapsize); 
    }
    in >> mapsize;
    in >> player.level >> player.xp; 
    in >> player.money; 
    in >> player.defence >> player.damage;
    in >> player.pos.x >> player.pos.y; 
    in >> player.hr; 
    in >> curLayer;
    if(curLayer<0||curLayer>=MAX_LAYER) curLayer=0;
    int af=0; in>>af; player.autoFight=(af!=0);
    in >> player.skin >> player.bagCap >> player.curWeapon >> player.curArmor;
    if(player.skin<0||player.skin>=SKIN_CNT) player.skin=0;
    if(player.bagCap<6) player.bagCap=6;
    in >> player.can_die;
    int cnt; 
    in >> cnt; 
    player.weapons.clear(); 
    for(int k=0;k<cnt;k++){
        int w; 
        in>>w; 
        player.weapons.push_back(w);
    }
    in >> cnt; 
    player.armors.clear(); 
    for(int k=0;k<cnt;k++){
        ArmorInv a; 
        in>>a.def>>a.dur; 
        player.armors.push_back(a);
    }
    if(player.curWeapon>=(int)player.weapons.size()) player.curWeapon=-1;
    if(player.curArmor>=(int)player.armors.size()) player.curArmor=-1;
    in.ignore(numeric_limits<streamsize>::max(),'\n');
    if(mapsize<1||mapsize>500){ 
        in.close(); 
        return false; 
    }
    for(int l=0;l<MAX_LAYER;l++){ 
        in>>layerSpawnX[l]>>layerSpawnY[l]; 
        layerReady[l]=false; 
    }
    in.ignore(numeric_limits<streamsize>::max(),'\n');
    for(int l=0;l<MAX_LAYER;l++){ 
        int ok=0; 
        for(int i=0;i<mapsize;i++){ 
            getline(in,mp[l][i]); 
            if((int)mp[l][i].size()==mapsize) ok++; 
        } 
        if(ok==mapsize) 
        layerReady[l]=true; 
    }
    in.close();
    cout << "存档读取成功！" << MAX_LAYER << " 层地图与背包已全部载入。" << endl;
    cout << "地图大小：" << mapsize << "  所在层：第" << (curLayer+1) << "层 " << layerTitle(curLayer) << endl;
    cout << "皮肤：" << skinDefs[player.skin].name << "  武器槽：" << player.curWeapon
         << "  护甲槽：" << player.curArmor << "  背包容量：" << player.bagCap << endl;
    return true;
}

//===== 战斗 =====
void drawBar(string label,double cur,double maxv,int width=20){
    if(cur<0)cur=0; 
    if(maxv<=0)maxv=1; 
    int n=(int)(width*cur/maxv+0.5); 
    if(n>width)n=width;
    cout<<label<<" ["; for(int i=0;i<width;i++) 
    cout<<(i<n?'#':'-'); cout<<"] "<<RESET;
    printf("%.2f/%.2f\n",cur,maxv);
}
string num2(double v){ char b[32]; snprintf(b,sizeof(b),"%.2f",v); return string(b); }
void drawWeaponKeys(){
    if(player.weapons.empty()){ 
        cout << "  (背包无武器, 徒手攻击)" << endl; 
        return; 
    }
    cout << "  武器(数字切换, 消耗一回合): ";
    for(size_t k=0;k<player.weapons.size();k++){
        const WeaponDef&w=weaponDefs[player.weapons[k]];
        cout << (int)(k+1) << ":" << w.name << ((int)k==player.curWeapon?"*":"") << "  ";
    }
    cout << endl;
}
bool fightMonster(char type){
    double mobMax=hpof(type), mobHp=mobMax; string msg="";
    printf("你遇到了第%d层 %s 的%c级怪, 它有%.2f点血\n", curLayer+1, layerTitle(curLayer).c_str(), type, mobHp);
    cout << "战斗开始! 每一回合按键选择你的行动..." << endl;
    bool autoMode=false;
    if(player.autoFight){ 
        cout<<BOLD<<CYAN<<"你已解锁自动打怪: 本场要自动吗? (Y 自动 / 其它键 手动)"<<RESET<<endl;
        char pk=get_ch(); 
        if('A'<=pk&&pk<='Z')pk+=32; 
        if(pk=='y')autoMode=true; 
    }
    if(autoMode) cout<<"自动战斗开始: 全程只用当前武器的普通攻击, 不会换武器/防御/重击/逃跑。"<<endl;
    this_thread::sleep_for(chrono::milliseconds(800));
    while(true){
        clear();
        cout<<BOLD; cout<<portalColor(curLayer)<<"===== 第"<<(curLayer+1)<<"层 "<<layerTitle(curLayer)<<" ====="<<RESET<<endl;
        cout<<BOLD<<"========== 遭遇战 ("<<type<<"级怪) =========="<<RESET<<endl;
        cout<<RED; drawBar("怪",mobHp,mobMax); 
        cout<<GREEN; 
        drawBar("我",player.hp,100.0);
        const WeaponDef &w = player.curW();
        double atk = player.damage + w.atk;
        printf("我方基础攻击 %.2f  武器[%s +%d]  有效攻击 %.2f  基础防御 %.2f%%\n",
            player.damage, w.name.c_str(), (int)w.atk, atk, player.defence);
        printf("特性: %s\n", w.tdesc.empty()?"无":w.tdesc.c_str());
        if(player.curArmor>=0 && player.curArmor<(int)player.armors.size()){
            cout<<YELLOW; double maxd=armorDefs[player.armors[player.curArmor].def].dur; double cd=player.armors[player.curArmor].dur;
            drawBar("甲",cd,maxd);
            printf("护甲: %s  当前护甲 %.2f%%  耐久%.0f/%.0f\n", armorDefs[player.armors[player.curArmor].def].name.c_str(), player.armorDefense(), cd, maxd);
        } else cout<<"护甲: 无"<<endl;
        if(player.can_die>0) printf("身上还有 %d 个不死图腾\n", player.can_die);
        cout<<"-------------------------------------------"<<endl;
        if(autoMode){ cout<<CYAN<<"自动战斗中... 每回合自动普通攻击"<<RESET<<endl; }
        else{
            cout<<"A/空格 普通攻击   S 防御(受伤-60%)"<<endl;
            cout<<"F 重击(伤害x2.2,70%命中)   Q 逃跑"<<endl;
            drawWeaponKeys();
        }
        cout<<"-------------------------------------------"<<endl;
        if(msg!="") cout<<MAGENTA<<msg<<RESET<<endl;
        char k;
        if(autoMode) k='a';
        else{ k=get_ch(); if('A'<=k&&k<='Z')k+=32; }
        double pd=0, dr=1.0;
        // 战斗内切换武器
        if(!autoMode && k>='1' && k<='9'){
            int pick=k-'1';
            if(pick>=(int)player.weapons.size()){ msg="无效武器编号, 请选 A/S/F/Q 或已有武器编号"; continue; }
            player.curWeapon=pick;
            msg="你换上了 "+weaponDefs[player.weapons[pick]].name+" (本回合仅换装, 未攻击)";
            double totalDef=player.defence+player.armorDefense(); double d0=damage(type,totalDef)*dr; player.hp-=d0;
            if(player.curArmor>=0&&player.curArmor<(int)player.armors.size()){ 
                player.armors[player.curArmor].dur-=1; 
                if(player.armors[player.curArmor].dur<0)player.armors[player.curArmor].dur=0; 
            }
            if(player.hp<=0){ 
                if(player.can_die>0){
                    player.can_die--;
                    player.hp=1;
                    msg="不死图腾被消耗, 你死里逃生!";
                } 
                else {
                    cout<<"你死了"<<endl;
                    this_thread::sleep_for(chrono::seconds(3));
                    exit(0);
                } 
            }
            this_thread::sleep_for(chrono::milliseconds(400)); continue;
        }
        if(k=='a'||k==' '){
            pd = atk * rdm(7,20)/10.0;
            if(w.trait=="crit" && rdm(1,100)<=(int)w.tvar){ pd*=2; msg="暴击! "; }
            else if(w.trait=="double" && rdm(1,100)<=(int)w.tvar){ pd*=2; msg="连击命中两次! "; }
            else if(w.trait=="heavy"){ 
                if(rdm(1,100)<=(int)w.tvar){ 
                    pd=0; 
                    msg="裂地锤落空, 你露出破绽! "; 
                    dr=1.2; } 
                    else { 
                        pd*=1.6; 
                        msg="巨力命中! "; 
                    } 
                }
            else msg="你发起普通攻击, ";
            if(pd>0){
                mobHp-=pd;
                if(w.trait=="lifesteal"){ 
                    double heal=pd*w.tvar/100.0; 
                    player.hp=min(player.hp+heal,100.0); 
                    msg+=num2(pd)+"伤害并吸血+"+num2(heal)+" ";
                }
                else msg+=num2(pd)+"点伤害";
            }
        }
        else if(k=='s'){ 
            dr=0.4; 
            msg="你举盾防御, 本回合受伤大幅降低"; 
        }
        else if(k=='f'){ 
            if(rdm(1,10)<=7){ 
                pd=atk*rdm(7,20)/10.0*2.2; 
                mobHp-=pd; 
                msg="重击命中! 造成"+num2(pd)+"点伤害"; 
            } else { dr=1.3; 
                msg="重击落空, 你露出破绽, 受到更多伤害"; 
            } 
        }
        else if(k=='q'){ 
            int rate=min(85,40+player.level*5); 
            if(rdm(1,100)<=rate){ 
                cout<<"逃跑成功!"<<endl; 
                return false; 
            } 
            dr=1.0; 
            msg="逃跑失败! 怪物趁机攻击你"; 
        }
        else{ 
            msg="无效操作, 请按 A / S / F / Q 或武器编号"; 
            continue; 
        }
        if(mobHp<=0){ printf("怪物被击败! 造成%.2f点伤害\n",pd); this_thread::sleep_for(chrono::milliseconds(600)); return true; }
        double totalDef=player.defence+player.armorDefense();
        // 守护者之戟格挡: 减少本回合受伤
        if(w.trait=="parry" && rdm(1,100)<=(int)w.tvar) dr*=0.5;
        double d=damage(type,totalDef)*dr; player.hp-=d;
        if(player.curArmor>=0 && player.curArmor<(int)player.armors.size() && player.armors[player.curArmor].dur>0 && d>0){
            player.armors[player.curArmor].dur-=1; 
            if(player.armors[player.curArmor].dur<0)player.armors[player.curArmor].dur=0;
            if(player.armors[player.curArmor].dur==0) msg+=" | 护甲已损坏! 请尽快修理";
        }
        if(pd>0) printf("你对怪造成了%.2f点伤害, 怪对你造成了%.2f点伤害\n",pd,d);
        else printf("你没有造成伤害, 怪对你造成了%.2f点伤害\n",d);
        if(player.hp<=0){ 
            if(player.can_die>0){ 
                player.can_die--; 
                player.hp=1; 
                msg="不死图腾被消耗, 你死里逃生!"; 
            } else { 
                cout<<"你死了"<<endl; 
                this_thread::sleep_for(chrono::seconds(3)); 
                exit(0); 
            } 
        }
        else msg+="  |  怪还剩"+num2(mobHp)+"点血";
        this_thread::sleep_for(chrono::milliseconds(400));
    }
}
//===== 主程序 =====
void giveNewbie(){
    player.weapons.push_back(0);      // 木剑
    player.curWeapon=0;
    player.skin=0;
    player.bagCap=6;
}
void showStatus(){
    printf("玩家信息:\n");
    printf("金钱：%d\n经验：%d级\n防御：%.2f%%\n攻击(基础)%.2f\n每步恢复%.2f血\n",player.money, player.level, player.defence, player.damage, player.hr);
    const WeaponDef&w=player.curW();
    printf("武器：%s (攻+%.0f)  特性:%s\n", w.name.c_str(), w.atk, w.tdesc.empty()?"无":w.tdesc.c_str());
    if(player.curArmor>=0 && player.curArmor<(int)player.armors.size()){
        ArmorInv&a=player.armors[player.curArmor];
        printf("护甲：%s  耐久%.0f/%.0f  护甲%.2f%%\n", armorDefs[a.def].name.c_str(), a.dur, (double)armorDefs[a.def].dur, player.armorDefense());
    } 
    else printf("护甲：无\n");
    printf("皮肤：%s\n", skinDefs[player.skin].name.c_str());
    printf("背包：%d/%d 格\n", player.bagUsed(), player.bagCap);
    printf("自动打怪：%s\n", player.autoFight?"已拥有(战斗开始可按Y自动,仅普攻)":"未拥有(商店250金币购买)");
    printf("所在层：第%d层 ", curLayer+1); cout<<portalColor(curLayer)<<layerTitle(curLayer)<<RESET<<endl;
    printf("已解锁层数：%d 层\n", unlockedLayer()+1);
}
void drawWild(int mapsize){
    for(int i=max(0,player.pos.x-10);i<min(player.pos.x+10,mapsize);i++){
        for(int j=max(0,player.pos.y-10);j<min(player.pos.y+10,mapsize);j++){
            if(i==player.pos.x&&j==player.pos.y){ printPlayer(); cout<<" "; }
            else if(mp[curLayer][i][j]=='$') cout<<YELLOW<<"$"<<RESET<<" ";
            else cout<<mp[curLayer][i][j]<<" ";
        }
        cout<<endl;
    }
}
int main(){
    player.hp=100.0;
    int mapsize;
    cout<<"是否导入存档?(Y:yes/N:no)"<<endl;
    char a; cin>>a;
    bool loaded=false;
    if(a=='N'){
        cout<<"输入地图大小(10-500, 将一次性生成 10 层)"<<endl; 
        cin>>mapsize;
        cout<<"游戏准备中... 正在预生成 10 层地图..."<<endl;
        mapsize=max(10,min(mapsize,500)); 
        curLayer=0; 
        giveNewbie(); 
        generateAllLayers(mapsize);
        player.pos.x=layerSpawnX[curLayer]; 
        player.pos.y=layerSpawnY[curLayer]; 
        loaded=true;
    } else if(a=='Y'){
        if(loadGame(mapsize)){ 
            for(int l=0;l<MAX_LAYER;l++) 
                if(!layerReady[l]) 
                    spawn_world(mapsize,l);
            player.pos.x=max(min(player.pos.x,mapsize-1),0); 
            player.pos.y=max(min(player.pos.y,mapsize-1),0); 
            loaded=true; }
        else if(mapsize>=1){ // V3/V4 载入基础属性后补生成地图
            for(int l=0;l<MAX_LAYER;l++){ 
                if(!layerReady[l]) 
                spawn_world(mapsize,l); 
            }
            layerReady[0]=true; for(int l=0;l<MAX_LAYER;l++){} // 保留已载层
            if(player.bagCap<6) player.bagCap=6;
            if(player.weapons.empty()){ 
                player.weapons.push_back(0); 
                player.curWeapon=0; 
            }
            player.pos.x=max(min(player.pos.x,mapsize-1),0); 
            player.pos.y=max(min(player.pos.y,mapsize-1),0); 
            loaded=true;
        }
        if(!loaded){
            cout<<"找不到存档或不可读, 将生成新地图。"<<endl;
            cout<<"输入地图大小(10-500, 将一次性生成 10 层)"<<endl; 
            cin>>mapsize;
            mapsize=max(10,min(mapsize,500)); 
            curLayer=0; giveNewbie(); 
            generateAllLayers(mapsize);
            player.pos.x=layerSpawnX[curLayer]; 
            player.pos.y=layerSpawnY[curLayer];
        }
    } else { cout<<"输入无效"; return 0; }
    cin.ignore(numeric_limits<streamsize>::max(),'\n');
    cout<<"游戏开始! W/A/S/D移动 P查看状态 Q存档退出 r回城(城内 S商店 B背包 X分解)"<<endl;
    drawWild(mapsize); clear();
    while(1){
        while(1){ // 野外
            cout<<portalColor(curLayer)<<"======== 当前: 第"<<(curLayer+1)<<"层 "<<layerTitle(curLayer)<<" | 怪血x"<<layerHpMul(curLayer)<<" 怪攻x"<<layerDmgMul(curLayer)<<" 奖励x"<<layerRewardMul(curLayer)<<" ========"<<RESET<<endl;
            drawWild(mapsize);
            int bx=player.pos.x, by=player.pos.y;
            char op=get_ch(); if('A'<=op&&op<='Z')op+=32;
            if(op=='w')player.pos.x--; 
            else if(op=='a')player.pos.y--; 
            else if(op=='s')player.pos.x++; 
            else if(op=='d')player.pos.y++;
            clear();
            if(op=='p') showStatus();
            else if(op=='q'){ 
                cout<<"是否结束游戏? Y是N否"<<endl; 
                char c; 
                cin>>c; 
                if(c=='Y'){ 
                    saveGame(mapsize); 
                    cout<<"存档已保存(含全部 "<<MAX_LAYER<<" 层地图与背包), 游戏结束。"<<endl; 
                    return 0; 
                } 
            }
            player.pos.x=max(min(player.pos.x,mapsize-1),0); 
            player.pos.y=max(min(player.pos.y,mapsize-1),0);
            char cell=mp[curLayer][player.pos.x][player.pos.y];
            if(cell=='$'){ int t=rdm(0,11); player.money+=chest[t]; player.xp+=chest[t]/3*2;
                printf("宝箱奖励: 金币%d, 经验%d, 目前金币%d\n", chest[t], chest[t]/3*2, player.money); mp[curLayer][player.pos.x][player.pos.y]=' '; 
            }
            else if(('A'<=cell&&cell<='E')||cell=='S'){
                char type=cell;
                if(fightMonster(type)){ 
                    reward(type); 
                    mp[curLayer][player.pos.x][player.pos.y]=' '; 
                }
                else { 
                    player.pos.x=bx; player.pos.y=by; 
                    cout<<YELLOW<<"你成功逃跑了, 该怪物仍留在原地。"<<RESET<<endl; 
                    this_thread::sleep_for(chrono::milliseconds(600)); 
                }
            }
            else if(op=='r') break;
            player.hp=min(player.hp+player.hr,100.0); 
            printf("你还剩%d点血\n",(int)player.hp);
            int cnt=player.level+1;
            while(player.xp>=cnt){ 
                player.level++; 
                cnt++; player.xp-=cnt; 
                player.damage+=0.5; 
                player.defence+=0.5; 
                player.hr+=0.2;
                cout<<"成功升级! 增加0.5伤害/0.5防御/0.2生命恢复\n";
                if(player.level==(unlockedLayer()+1)*LAYER_GAP && unlockedLayer()<MAX_LAYER-1)
                    cout<<BOLD<<MAGENTA<<"等级提升! 主城出现了新的传送门, 回城(r)即可查看。"<<RESET<<endl; 
            }
            if(player.hp<=0){ 
                cout<<"你死了"<<endl; 
                return 0; 
            }
        }
        int cx=1,cy=1;
        while(1){ // 主城
            clear(); 
            buildCity(); 
            drawCity(cx,cy); 
            drawCityTips();
            char o=get_ch(); 
            if('A'<=o&&o<='Z')o+=32;
            if(o=='w'&&cx>0)cx--; 
            else if(o=='a'&&cy>0)cy--; 
            else if(o=='s'&&cx<9)cx++; 
            else if(o=='d'&&cy<49)cy++;
            if(main_city[cx][cy]=='#'){ 
                if(o=='w')cx++; 
                else if(o=='a')cy++; 
                else if(o=='s')cx--; 
                else if(o=='d')cy--; 
            }
            if(main_city[cx][cy]=='S') openShop();
            else if(main_city[cx][cy]=='B') openBag();
            else if(main_city[cx][cy]=='X') openForge();
            if(isPortalChar(main_city[cx][cy])){
                int nl=charToLayer(main_city[cx][cy]);
                if(nl<=unlockedLayer()){ 
                    curLayer=nl; 
                    if(!layerReady[curLayer]) 
                        spawn_world(mapsize,curLayer);
                    clear(); cout<<portalColor(curLayer)<<"你踏入了传送门: 第"<<(curLayer+1)<<"层 "<<layerTitle(curLayer)<<RESET<<endl;
                    printf("本层怪血 x%.2f, 怪攻 x%.2f, 经验金币奖励 x%.2f\n", layerHpMul(curLayer), layerDmgMul(curLayer), layerRewardMul(curLayer));
                    cout<<"本层地图开局已预生成, 直接切换(残留的怪与宝箱保持原样)。"<<endl;
                    player.pos.x=layerSpawnX[curLayer]; player.pos.y=layerSpawnY[curLayer];
                    this_thread::sleep_for(chrono::milliseconds(900));
                    break; 
                }
            }
        }
        clear();
    }
    return 0;
}
