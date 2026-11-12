
#include <iostream>

int main()
{
	// 1. 动态申请内存
	int *data = new int[5];

	for(int i = 0; i < 5; ++i) {
		data[i] = i + 1;
	}

	// 2. 提前释放内存
	delete[] data;
	delete[] data;

	// 3. 继续访问已经释放的内存
	std::cout << data[0] << std::endl;

	return 0;
}
