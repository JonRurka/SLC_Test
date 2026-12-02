//
// Created by jon on 11/30/26.
//

#include "../include/Complex_Tests.h"

#include "Functionality_Tests.h"
#include "slcompute_base.h"
#include <complex.h>
#include "Utilities.h"
#include <vector>

#include <gsl/gsl_complex_math.h>

using namespace SLCompute;
using namespace SLCompute::complex;




#define test_res_complex_1(_func_, _p1_) \
    do_test_1(complex, gsl_complex, m_complex[0], Extract_Complex, to_sl_complex_vec, complex_vector_equal, print_complex_vecs, _func_, _p1_)

#define test_res_complex_2(_func_, _p1_, _p2_) \
    do_test_2(complex, gsl_complex, m_complex[0], Extract_Complex, to_sl_complex_vec, complex_vector_equal, print_complex_vecs, _func_, _p1_, _p2_)

#define test_res_complex_3(_func_, _p1_, _p2_, _p3_) \
    do_test_3(complex, gsl_complex, m_complex[0], Extract_Complex, to_sl_complex_vec, complex_vector_equal, print_complex_vecs, _func_, _p1_, _p2_, _p3_)

#define test_res_complex_4(_func_, _p1_, _p2_, _p3_, _p4_) \
    do_test_4(complex, gsl_complex, m_complex[0], Extract_Complex, to_sl_complex_vec, complex_vector_equal, print_complex_vecs, _func_, _p1_, _p2_, _p3_, _p4_)



#define test_res_float_1(_func_, _p1_) \
    do_test_1(complex, float, m_float[0], Extract_Float, , float_vec_equal, print_float_vecs, _func_, _p1_)

#define test_res_float_2(_func_, _p1_, _p2_) \
    do_test_2(complex, float, m_float[0], Extract_Float, , float_vec_equal, print_float_vecs, _func_, _p1_, _p2_)

#define test_res_float_3(_func_, _p1_, _p2_, _p3_) \
    do_test_3(complex, float, m_float[0], Extract_Float, , float_vec_equal, print_float_vecs, _func_, _p1_, _p2_, _p3_)

#define test_res_float_4(_func_, _p1_, _p2_, _p3_, _p4_) \
    do_test_4(complex, float, m_float[0], Extract_Float, , float_vec_equal, print_float_vecs, _func_, _p1_, _p2_, _p3_, _p4_)



namespace {
    std::vector<gsl_complex> to_gsl_complex_vec(const std::vector<Complex>& a) {
        std::vector<gsl_complex> res;
        res.reserve(a.size());
        for (auto v : a) {
            gsl_complex gsl_v;
            GSL_REAL(gsl_v) = v.real;
            GSL_IMAG(gsl_v) = v.imaginary;
            res.push_back(gsl_v);
        }
        return res;
    }

    std::vector<Complex> to_sl_complex_vec(const std::vector<gsl_complex>& a) {
        std::vector<Complex> res;
        res.reserve(a.size());
        for (auto v : a) {
            Complex sl_v {static_cast<float>(GSL_REAL(v)), static_cast<float>(GSL_IMAG(v))};
            res.push_back(sl_v);
        }
        return res;
    }

}


bool Complex_Tests::Setup(Settings test_settings) {
    test_size = test_settings.test_size;

    ProgramController::ProgramSettings settings{};
    Log(0, "Complex_Tests: Create program controllers.");
    m_program = ProgramController::Create(settings);

    Log(0, "Complex_Tests: Create Pools.");

    ProgramController::PoolSettings pool_settings{};
    pool_settings.x_size = test_size;
    pool_settings.type = test_settings.pool_type;

    m_pool = ProgramController::CreatePool(m_program, pool_settings);

    m_complex.reserve(MAX_PARAM + 1);
    m_complex_gsl_cpu.reserve(MAX_PARAM + 1);
    m_complex_cpu.reserve(MAX_PARAM + 1);

    m_float.reserve(MAX_PARAM + 1);
    m_float_gsl_cpu.reserve(MAX_PARAM + 1);

    // Empty CPU-side buffers.
    m_complex_cpu.push_back(std::vector<Complex>());
    m_complex_gsl_cpu.push_back(std::vector<gsl_complex>());
    m_float_gsl_cpu.push_back(std::vector<float>());

    // create result buffers.
    m_complex.push_back(m_pool->Get_Complex());
    m_float.push_back(m_pool->Get_Float());

    // Create parameter buffers.
    for (int i = 0; i < MAX_PARAM; i++) {

        auto p_val_complex = get_random_complex_vec(test_size, 1.0f);
        m_complex_cpu.push_back(p_val_complex);
        m_complex_gsl_cpu.push_back(to_gsl_complex_vec(p_val_complex));
        m_complex.push_back(m_pool->Get_Complex(p_val_complex));

        auto p_val_float = get_random_float_vec(test_size, 1.0f);
        m_float_gsl_cpu.push_back(p_val_float);
        m_float.push_back(m_pool->Get_Float(p_val_float));
    }

    ProgramController::Start(m_program);

    for (int i = 1; i < MAX_PARAM + 1; i++) {
        //Log(0, "P %d", i);

        //Log(1, "Complex 0: { %f, %f }", m_complex_cpu[i][0].real, m_complex_cpu[i][0].imaginary);
        //Log(1, "{ %f, %f }", GSL_REAL(m_complex_gsl_cpu[i][0]), GSL_IMAG(m_complex_gsl_cpu[i][0]));

        //Complex pc = m_pool->Extract_Complex(m_complex[i])[0];
        //Log(1, "{ %f, %f }", pc.real, pc.imaginary);


        //Log(1, "Float 0: %f", m_float_gsl_cpu[i][0]);

        //float pf = m_pool->Extract_Float(m_float[i])[0];
        //Log(1, "%f", pf);
    }


    return true;
}

bool Complex_Tests::Run() {
    bool total_passed = true;

    // 2-complex → complex
    test_res_complex_2(complex_add, complex, complex)
    test_res_complex_2(complex_sub, complex, complex)
    test_res_complex_2(complex_mul, complex, complex)
    test_res_complex_2(complex_div, complex, complex)

    // 1-complex → float
    test_res_float_1(complex_arg, complex)
    test_res_float_1(complex_abs, complex)
    test_res_float_1(complex_abs2, complex)
    test_res_float_1(complex_logabs, complex)

    // complex + real → complex
    test_res_complex_2(complex_add_real, complex, float)
    test_res_complex_2(complex_sub_real, complex, float)
    test_res_complex_2(complex_mul_real, complex, float)
    test_res_complex_2(complex_div_real, complex, float)
    test_res_complex_2(complex_add_imag, complex, float)
    test_res_complex_2(complex_sub_imag, complex, float)
    test_res_complex_2(complex_mul_imag, complex, float)
    test_res_complex_2(complex_div_imag, complex, float)

    // unary complex → complex
    test_res_complex_1(complex_conjugate, complex)
    test_res_complex_1(complex_inverse, complex)
    test_res_complex_1(complex_negative, complex)

    // elementary functions
    test_res_complex_1(complex_sqrt, complex)
    test_res_complex_1(complex_sqrt_real, float)
    test_res_complex_2(complex_pow, complex, complex)
    test_res_complex_2(complex_pow_real, complex, float)
    test_res_complex_1(complex_exp, complex)
    test_res_complex_1(complex_log, complex)
    test_res_complex_1(complex_log10, complex)
    test_res_complex_2(complex_log_b, complex, complex)

    // trigonometric
    test_res_complex_1(complex_sin, complex)
    test_res_complex_1(complex_cos, complex)
    test_res_complex_1(complex_sec, complex)
    test_res_complex_1(complex_csc, complex)
    test_res_complex_1(complex_tan, complex)
    test_res_complex_1(complex_cot, complex)

    // inverse trigonometric
    test_res_complex_1(complex_arcsin, complex)
    test_res_complex_1(complex_arcsin_real, float)
    test_res_complex_1(complex_arccos, complex)
    test_res_complex_1(complex_arccos_real, float)
    test_res_complex_1(complex_arcsec, complex)
    test_res_complex_1(complex_arcsec_real, float)
    test_res_complex_1(complex_arccsc, complex)
    test_res_complex_1(complex_arccsc_real, float)
    test_res_complex_1(complex_arctan, complex)
    test_res_complex_1(complex_arccot, complex)

    // hyperbolic
    test_res_complex_1(complex_sinh, complex)
    test_res_complex_1(complex_cosh, complex)
    test_res_complex_1(complex_sech, complex)
    test_res_complex_1(complex_csch, complex)
    test_res_complex_1(complex_tanh, complex)
    test_res_complex_1(complex_coth, complex)

    // inverse hyperbolic
    test_res_complex_1(complex_arcsinh, complex)
    test_res_complex_1(complex_arccosh, complex)
    test_res_complex_1(complex_arccosh_real, float)
    test_res_complex_1(complex_arcsech, complex)
    test_res_complex_1(complex_arccsch, complex)
    test_res_complex_1(complex_arctanh, complex)
    test_res_complex_1(complex_arctanh_real, float)
    test_res_complex_1(complex_arccoth, complex)

    return total_passed;
}

bool Complex_Tests::Dispose() {
    Log(0, "Complex_Tests: Dispose program controller.");
    ProgramController::DisposeProgram(m_program);
    return true;
}
