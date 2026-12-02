//
// Created by jon on 11/25/26.
//

#ifndef SLC_TEST_TEST_DRIVER_H
#define SLC_TEST_TEST_DRIVER_H

#include "Test.h"

#include "Functionality_Tests.h"
#include "Complex_Tests.h"

#include <memory>
#include <vector>


class Test_Driver {
public:
    Test_Driver() {
        m_tests.push_back(std::make_unique<Functionality_Tests>());
        m_tests.push_back(std::make_unique<Complex_Tests>());
    }

    void Global_Setup();
    void Run_Tests();

private:

    constexpr static int TEST_SIZE = 1000000;

    std::vector<std::unique_ptr<Test>> m_tests;

};


#endif //SLC_TEST_TEST_DRIVER_H
