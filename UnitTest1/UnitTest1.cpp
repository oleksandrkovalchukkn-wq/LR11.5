#include "pch.h"
#include "CppUnitTest.h"
#include "../LR11.5/LR11.5.cpp"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace UnitTest1
{
	TEST_CLASS(UnitTest1)
	{
	public:
		
		TEST_METHOD(TestMethod1)
		{
			const char* testFaculty = "F3";
			const char* nonExistentFile = "fake_file.bin";

			double actualFund = calculateTotalFundInFaculty(nonExistentFile, testFaculty);

			double expectedFund = -1.0;
			Assert::AreEqual(expectedFund, actualFund);
		}
	};
}
