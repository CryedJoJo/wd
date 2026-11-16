//17课 堆排序 2023年4月19日15:31:32
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h> //memcpy();

typedef int ElemType;
typedef struct {
	ElemType *elem;     //数组地址
	int       TableLen; //记录数组的元素个数
} SSTable;

//初始化动态数组
void ST_Init(SSTable &ST, int len)
{
	ST.TableLen = len;
	ST.elem     = (ElemType *)calloc(1, ST.TableLen * sizeof(ElemType)); //申请一块堆空间，当数组使用

	srand(time(NULL)); //随机数生成，每次随机10个元素
	for(int i = 0; i < ST.TableLen; ++i) {
		ST.elem[i] = rand() % 100; //生成的数介于0~99
	}
}

//打印数组中的元素
void ST_print(SSTable ST)
{
	for(int i = 0; i < ST.TableLen; ++i) {
		printf("%3d", ST.elem[i]);
	}
	printf("\n");
}

void swap(ElemType &a, ElemType &b)
{
	int tmp;
	tmp = a;
	a   = b;
	b   = tmp;
}
//建立大根堆
void AdjustDown(ElemType A[], int dad, int len)
{
	int son = dad * 2 + 1;
	while(son < len) {
		if(son + 1 < len && A[son + 1] > A[son]) {
			son++;
		}
		if(A[dad] < A[son]) {
			swap(A[dad], A[son]);
			dad = son;
			son = dad * 2 + 1;
		} else {
			break;
		}
	}
}
void HeapSort(ElemType A[], int len)
{
	//把数组建立成大根堆
	int dad = len / 2 - 1;
	for(; dad >= 0; --dad) {
		AdjustDown(A, dad, len);
	}
	swap(A[0], A[len - 1]);
	for(int i = len - 1; 0 < i; --i) { //上一句swap代码使数组元素排出一位最大值，所以i从len-1开始排剩下的len-1个元素
		AdjustDown(A, 0, i);
		swap(A[0], A[i - 1]);
	}
}

void quicksort1(int *arr, int low, int high)
{
	if(low < high) {
		int left     = low;
		int right     = high;
		int pivot = arr[low];
		while(left < right) {
			while(left < right && arr[left] >= pivot)
				right--;
			if(left < right)
				arr[left++] = arr[right];
			while(left < right && arr[left] < pivot)
				left++;
			if(left < right)
				arr[right--] = arr[left];
		}
		arr[left] = pivot;
		quicksort1(arr, low, left - 1);
		quicksort1(arr, left + 1, high);
	}
}

void heapSort(ElemType* A, int n){
	int dad = n/2 - 1;
	for(int i = dad; i >= 0; i--) {
		adjustDown(A, i, n);
	}
	swap(A[0], A[n - 1]);
	for(int last = n - 1; last > 0; --last) {
		adjustDown(A, 0, last);
		swap(A[0], A[last - 1]);
	}
}

void adjustDown(ElemType A[], int dad, int len){

}

void quicksort()
{
}

int main()
{
	printf("main:\n");
	SSTable ST;
	ST_Init(ST, 10);
	//ST_print(ST);
	ElemType A[10] = {11, 9, 6, 17, 29, 2, 4, 61, 33, 14};
	memcpy(ST.elem, A, sizeof(A)); //这是为了降低调试难度，每次数组数据固定而设计
	ST_print(ST);

	HeapSort(ST.elem, 10);
	ST_print(ST);

	return 0;
}