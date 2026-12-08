#include <iostream>
#include <algorithm>
using namespace std;
long long n,d,ans,t;
long long cow[1000001]={};
void sound(long long a){
	for(long long j=1;a+j<n;j++){
		if(cow[a+j]-cow[a]>d)break;
		ans++;
	}
}
int main() {
	ios::sync_with_stdio(false);
    cin.tie(nullptr);
	cin>>n;
    cin>>d;
    ans = 0;
    for(long long i=0;i<n;i++){
    	cin>>cow[i];
	}
	sort(cow, cow + n);
	for(long long i=0;i<n;i++){
    	sound(i);
	}
	cout<<ans;
    return 0;
}

