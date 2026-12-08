#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <random>
#include <fstream> 
using namespace std;
string mp[509] = {};
const int hp_e[6] = {5,10,22,35,50,65};
const double damage_x[6] = {1,3,5,7,11,15};
const int add_xp[6] = {1,2,4,8,16,32};
const int add_money[6] = {5,10,15,25,35,50};
const int chest[12] = {5,5,5,5,6,6,6,7,7,8,8,9};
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
    vector<int> effects;
    Player() : hp(100.0), level(0), money(0), xp(0), damage(1),defence(0),hr(1) {}
};
Player player;
//取随机
int rdm(int start,int end){
    uniform_int_distribution<int> dis_int(start, end);
    return dis_int(gen);
}
void reward(char type){
    static int a[] = {1,1,1,1,1,2};
    int tmp = a[rdm(0,5)];
    if('A'<=type&&'E'>=type){
        player.xp+=add_xp['E'-type]*tmp;
        player.money+=add_money['E'-type]*tmp;
    }
    player.xp+=add_xp[5]*tmp;
    player.money+=add_money[5]*tmp;
    printf("战斗胜利！获得 %d 经验, %d 金币\n", add_xp[5]*tmp, add_money[5]*tmp);
}
//计算伤害
double damage(char type,int defence){
    double tmp = rdm(7,13)*1.0/10;
    if('A'<=type&&'E'>=type){
        return damage_x['E'-type]*tmp*(1.0-defence*1.0/100);
    }
    return damage_x[5]*tmp*(1.0-defence*1.0/100);
}
//计算血量
double hp(char type){
    double tmp = rdm(10,12)*1.0/10;
    if('A'<=type&&'E'>=type){
        return hp_e['E'-type]*tmp;
    }
    return hp_e[5]*tmp;
}
//生成世界
void spawn_world(int size = 100){
    for(int i = 0;i<size;i++){
        for(int j = 0;j<size;j++){
            int seed = rdm(1,100);
            if(seed<15) mp[i]+= '$';
            else if(seed<30) mp[i]+= ' ';
            else if(seed<60) mp[i]+= 'E';
            else if(seed<75) mp[i]+= 'D';
            else if(seed<85) mp[i]+= 'C';
            else if(seed<93) mp[i]+= 'B';
            else if(seed<98) mp[i]+= 'A';
            else mp[i] += 'S';
        }
    }
}
//游戏开始！！！
int main(){
    char charactor = ' ';
    player.hp = 100.0;
    int mapsize;
    //cin>>charactor;
    cout<<"是否导入存档?(Y:yes/N:no)"<<endl;
    char a;
    cin>>a;
    if(a == 'N'){
        cout<<"输入地图大小"<<endl;
        cin>>mapsize;
        cout<<"游戏准备中..."<<endl;
        mapsize = (mapsize<=500?mapsize:300);
        spawn_world(mapsize);
        cout<<"地图生成成功,正在寻找出生点..."<<endl;
        char spawnplace = '*';
        int rdmidx;
        int try_times = 0;
        while(spawnplace != ' '){
            try_times++;
            if(try_times>=5000){
               mp[0][0] = ' ';
                player.pos.x = 0;
                player.pos.y = 0;
            }
            rdmidx = rdm(0,mapsize*mapsize-1);
            spawnplace = mp[rdmidx/mapsize][rdmidx%mapsize];
            player.pos.x = rdmidx/mapsize;
            player.pos.y = rdmidx%mapsize;
        }
    }
    else if(a == 'Y'){
        ifstream in("save.txt");
        if(!in){
            cout << "找不到存档文件save.txt,将生成新地图。" << endl;
            cout << "输入地图大小" << endl;
            cin >> mapsize;
            mapsize = (mapsize <= 500 ? mapsize : 300);
            spawn_world(mapsize);
        } else {
            in >> mapsize;
            in >> player.level >> player.xp;
            in >> player.money;
            in >> player.defence >> player.damage;
            in >> player.pos.x >> player.pos.y;
            in >> player.hr;
            in.ignore();
            for(int i = 0;i<mapsize;i++){   
                getline(in, mp[i]);
            }
            in.close();
            cout << "存档读取成功！" << endl;
            cout << "地图大小：" << mapsize << endl;
            cout << "出生点：(" << player.pos.x << "," << player.pos.y << ")" << endl;
        }
    }
    else {cout<<"输入无效";return 0;}
    cout << "游戏开始！W/A/S/D移动,P查看状态,Q存档退出" << endl;
    while(1){
        for(int i = max(0,player.pos.x-10);i<min(player.pos.x+10,mapsize);i++){
            for(int j = max(0,player.pos.y-10);j<min(player.pos.y+10,mapsize);j++){
                if(i == player.pos.x&& j == player.pos.y)cout<<"@"<<" ";
                else cout<<mp[i][j]<<" ";
            }
            cout<<endl;
        }
        //cout<<"输入移动操作(w:前)";
        char op;
        cin>>op;
        if(op == 'w')player.pos.x--;
        else if(op == 'a')player.pos.y--;
        else if(op == 's')player.pos.x++;
        else if(op == 'd')player.pos.y++;
        else if(op == 'p'){
            int cnt = player.level+1;
            while(player.xp>=cnt){
                player.level++;
                cnt++;
                player.xp-=cnt;
            }
            printf("玩家信息:\n");
            printf("金钱：%d\n",player.money);
            printf("经验：%d级\n",player.level);
            printf("防御：%.2f",player.defence);cout<<"%"<<endl;
            printf("攻击%.2f\n",player.damage);
            printf("目前每步恢复%.2f点血量\n",player.hr);
        }
        else if(op == 'q'){
            cout<<"是否结束游戏?  Y是N否"<<endl;
            char choose;
            cin>>choose;
            if(choose == 'Y'){
                ofstream out("save.txt");
                out << mapsize << "\n";
                out << player.level << " " << player.xp << "\n";
                out << player.money << "\n";
                out << player.defence << " " << player.damage << "\n";
                out << player.pos.x << " " << player.pos.y << "\n";
                out << player.hr << "\n";
                for(int i = 0;i<mapsize;i++){
                   out << mp[i] << "\n";
                }
                out.close();
                cout << "存档已保存，游戏结束。" << endl;
                return 0;
            }
        }
        player.pos.x = max(min(player.pos.x,mapsize-1),0);
        player.pos.y = max(min(player.pos.y,mapsize-1),0);
        if(mp[player.pos.x][player.pos.y] == '$'){//爆金币
            int tmp = rdm(0,11);
            player.money+=chest[tmp];
            player.xp+=chest[tmp]/3*2;
            printf("宝箱奖励：金币%d枚，",chest[tmp]);
            printf("经验%d点，",chest[tmp]/3*2);
            printf("目前金币有%d枚\n",player.money);
            mp[player.pos.x][player.pos.y] = ' ';
        }
        else if(('A'<=mp[player.pos.x][player.pos.y]&&mp[player.pos.x][player.pos.y]<='E')||mp[player.pos.x][player.pos.y] == 'S'){
            char type = mp[player.pos.x][player.pos.y];
            double tmp = hp(type);
            printf("你遇到了%c级怪,它有%.2f点血\n",type,tmp);
            while(tmp>0){
                double d = damage(type,player.defence);
                double d1 = player.damage*rdm(7,20)*1.0/10;
                player.hp-=d;
                tmp-=d1;
                printf("怪物对你造成了%.2f点伤害,你对怪物造成了%.2f点伤害\n",d,d1);
                printf("你还剩%d点血\n",(int)player.hp);
                if(player.hp<=0){
                    cout<<"你死了"<<endl;
                    return 0;
                }
            }
            reward(type);
            mp[player.pos.x][player.pos.y] = ' ';
        }
        player.hp = min(player.hp+player.hr,100.0);
        printf("你还剩%d点血\n",(int)player.hp);
        int cnt = player.level+1;
        while(player.xp>=(int)sqrt(cnt*cnt*cnt)){
            player.level++;
            cnt++;
            player.xp-=cnt;
            player.damage+=0.1;
            player.defence+=0.1;
            player.hr+=0.05;
            cout<<"成功升级！增加0.1点伤害，0.1防御，0.05生命恢复速度\n";
        }
        system("clear");
        if(player.hp<=0){
            cout<<"你死了"<<endl;
            return 0;
        }
    }
    return 0;
}
