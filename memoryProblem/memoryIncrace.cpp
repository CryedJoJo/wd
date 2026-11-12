
#include <iostream>
#include <vector>
#include <unistd.h>

int main()
{
	// 保存申请的内存地址
	std::vector<char *> buffers;

	int i = 4;
	while(1) {
		// 每次申请 4KB 内存
		char *buffer = new char[4096];

		// 保存指针，但没有释放对应内存
		buffers.push_back(buffer);

		std::cout << "申请了一块 4KB 内存" << std::endl;

		sleep(1);
	}

	return 0;
}
