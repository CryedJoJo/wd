
#include <iostream>
#include <algorithm>
using namespace std;

// 向下调整，维护大根堆
void adjustDown(int arr[], int dad, int len)
{
	int son = dad * 2 + 1;

	while(son < len) {
		// 找到较大的子节点
		if(son + 1 < len && arr[son + 1] > arr[son]) {
			son++;
		}

		if(arr[dad] < arr[son]) {
			swap(arr[dad], arr[son]);
			dad = son;
			son = dad * 2 + 1;
		} else {
			break;
		}
	}
}
// 堆排序
void heapSort(int arr[], int n)
{
	// 建立大根堆
	for(int i = n / 2 - 1; i >= 0; i--) {
		adjustDown(arr, i, n);
	}
	// 依次将堆顶最大值放到数组末尾
	for(int i = n - 1; i > 0; i--) {
		swap(arr[0], arr[i]);
		adjustDown(arr, 0, i);
	}
}

void quickSort(int arr[], int low, int high)
{
	if(low >= high)
		return;

	int left = low, right = high;
	int pivot = arr[low];

	while(left < right) {
		while(left < right && arr[right] >= pivot) right--;
		arr[left] = arr[right];

		while(left < right && arr[left] <= pivot) left++;
		arr[right] = arr[left];
	}

	arr[left] = pivot;

	quickSort(arr, low, left - 1);
	quickSort(arr, left + 1, high);
}

int main()
{
	int arr[] = {11, 9, 6, 17, 29, 2, 4, 61, 33, 14};
	int n     = sizeof(arr) / sizeof(arr[0]);

	heapSort(arr, n);

	for(int i = 0; i < n; i++) {
		cout << arr[i] << " ";
	}

	return 0;
}
