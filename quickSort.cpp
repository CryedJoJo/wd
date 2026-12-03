#include <iostream>
#include <vector>
using namespace std;

void quickSort(vector<int> v){
	int poivt = v[0];
	int left  = 0;
	int right = v.size();
	while(left < right){

		while(left < right && poivt < v[right]) right--;
		v[0] = v[right];
		while(left < right && poivt > v[left]) left++;
        v[right] = 
	}

	
}

int main(){
	vector<int> v{1, 22, 2, 4, 5, 12};
	quickSort(v);
}