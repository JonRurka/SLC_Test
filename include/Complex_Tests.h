//
// Created by jon on 11/30/26.
//

#ifndef SLC_TEST_COMPLEX_TESTS_H
#define SLC_TEST_COMPLEX_TESTS_H

#include "Test.h"
#include "slcompute_base.h"

#include <gsl/gsl_complex.h>

class Complex_Tests : public Test  {
    public:

    std::string Name() override {return "Complex_Tests";}

    bool Setup(Settings) override;
    bool Run() override;
    bool Dispose() override;

private:

    size_t test_size = 10;
    constexpr static int MAX_PARAM = 4;

    ProgramController::ProgramInstance m_program {0};
    PoolInstance m_pool;

    std::vector<std::vector<Complex>> m_complex_cpu;
    std::vector<std::vector<gsl_complex>> m_complex_gsl_cpu;
    std::vector<std::vector<float>> m_float_gsl_cpu;

    std::vector<SL_Complex> m_complex;
    std::vector<SL_Float> m_float;

};


#endif //SLC_TEST_COMPLEX_TESTS_H
