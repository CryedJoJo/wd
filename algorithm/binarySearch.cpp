#include <iostream>
#include <vector>

using std::vector;

int binarySearch(vector<int> &nums, int target)
{
	int left = 0, right = nums.size() - 1;

	while(left <= right) {
		int mid = left + (right - left) / 2;

		if(nums[mid] == target)
			return mid;
		else if(nums[mid] < target)
			left = mid + 1;
		else
			right = mid - 1;
	}

	return -1;
}

int main()
{
	vector<int> nums{1, 2, 4, 6, 66, 123, 412};

	std::cout << nums[binarySearch(nums, 66)] << std::endl;
	return 0;
}