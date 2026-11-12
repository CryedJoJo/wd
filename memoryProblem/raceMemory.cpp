
#include <iostream>
#include <vector>
#include <thread>

std::vector<int> results;

void worker(int id)
{
	for(int i = 0; i < 10000; ++i) {
		// 多个线程同时修改同一个 vector
		results.push_back(id * 10000 + i);
	}
}

int main()
{
	std::thread t1(worker, 1);
	std::thread t2(worker, 2);
	std::thread t3(worker, 3);

	t1.join();
	t2.join();
	t3.join();

	std::cout << "结果数量：" << results.size() << std::endl;

	return 0;
}
