#include<bits/stdc++.h>
using namespace std;
int main(){
        long long int f;
        cin >> f;
	if (f<=0)
		cout << 0 << endl;
	else{
        	long long int c=0,x=1,y=f;
        	while (x<=f && y>=0){
                	if (x*x + y*y < f*f){
                        	c+= y + 1;
                        	x++;
                	}
                	else
                        	y--;
		}
        	cout << 4*c+ 1 << endl;
	}
        return 0;
}
