//
// Created by jon on 11/25/26.
//

#include "Test_Driver.h"

#include "slcompute.h"
#include <vector>
#include <string>

#include <SLC_Program.h>
#include <SLC_ComputePool.h>
#include <SLC_Structures.h>
#include <complex.h>

#include <SLC_ComputePool_private.h>

#include <cmath>

#include "Utilities.h"

using namespace SLCompute;

namespace {

}

void Test_Driver::Global_Setup() {
    printf("Test_Driver: Enable Complex Program.\n");
    ProgramController::Enable(ProgramController::Programs::COMPLEX);

    printf("Test_Driver: Create program controller.\n");
    SL_Complex_struct::Enable();

    Test::Init_RND();
}

void Test_Driver::Run_Tests()
{
    Test::Settings test_settings{};
    test_settings.test_size = TEST_SIZE;
    test_settings.pool_type = PoolType::Static;

    for (const auto& t : m_tests) {
        printf("Running Test: %s\n", t->Name().c_str());

        printf("\tExecuting Test Setup...\n");
        bool setup_res = t->Setup(test_settings);
        printf("\tTest Setup: %s\n", Test::test_result(setup_res).c_str());

        printf("\tExecuting Test Run...\n");
        bool run_res = t->Run();
        printf("\tTest Run: %s\n", Test::test_result(run_res).c_str());

        printf("\tExecuting Test Dispose...\n");
        bool dispose_res = t->Dispose();
        printf("\tTest Dispose: %s\n", Test::test_result(dispose_res).c_str());

        if (!(setup_res && run_res && dispose_res)) {
            printf("\tTest Failed!\n");
            break;
        }
    }
}


