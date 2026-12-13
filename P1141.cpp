#include<iostream>
#include<stack>
using namespace std;
const int N=1005;
char mp[N][N];
int id[N][N],sz[N*N],n,m,tot;
int dx[]={-1,1,0,0},dy[]={0,0,-1,1};
void dfs_stack(int x,int y,int now_id){
    stack<pair<int,int>>st;
    st.push({x,y});
    id[x][y]=now_id;
    sz[now_id]=0;
    while(!st.empty()){
        auto p=st.top();st.pop();
        int nx=p.first,ny=p.second;
        sz[now_id]++;
        for(int k=0;k<4;k++){
            int tx=nx+dx[k],ty=ny+dy[k];
            if(tx>=1&&tx<=n&&ty>=1&&ty<=n){
                if(mp[tx][ty]!=mp[nx][ny]&&id[tx][ty]==0){
                    id[tx][ty]=now_id;
                    st.push({tx,ty});
                }
            }
        }
    }
}
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    cin>>n>>m;
    for(int i=1;i<=n;i++)cin>>mp[i]+1;
    tot=0;
    for(int i=1;i<=n;i++)
        for(int j=1;j<=n;j++)
            if(id[i][j]==0)dfs_stack(i,j,++tot);
    while(m--){
        int x,y;cin>>x>>y;
        cout<<sz[id[x][y]]<<'\n';
    }
    return 0;
}

