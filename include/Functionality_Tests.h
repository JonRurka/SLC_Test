//
// Created by jon on 11/25/26.
//

#ifndef SLC_TEST_FUNCTIONALITY_TESTS_H
#define SLC_TEST_FUNCTIONALITY_TESTS_H

#include "Test.h"
#include "slcompute_base.h"

using namespace SLCompute;

class Functionality_Tests : public Test {
public:

    std::string Name() override {return "Functionality_Tests";}

    bool Setup(Settings) override;
    bool Run() override;
    bool Dispose() override;

private:

    size_t test_size = 10;


    bool Create_Test_Pools();

    bool Basic_Dynamic_Functionality_Test();

    bool Cross_Pool_Test_Static_Res();
    bool Cross_Pool_Test_Dynamic_Res();

    ProgramController::ProgramInstance m_program_t1 {0};
    PoolInstance m_t1_dynamic_pool_instance_1;

    ProgramController::ProgramInstance m_program_t2 {0};
    PoolInstance m_t2_static_pool_instance_1;
    PoolInstance m_t2_dynamic_pool_instance_2;

    ProgramController::ProgramInstance m_program_t3 {0};
    PoolInstance m_t3_static_pool_instance_1;
    PoolInstance m_t3_dynamic_pool_instance_2;
};


#endif //SLC_TEST_FUNCTIONALITY_TESTS_H
