//
// Created by jon on 11/25/26.
//

#include "Functionality_Tests.h"
#include "slcompute_base.h"
#include <complex.h>
#include "Utilities.h"
#include <vector>

using namespace SLCompute;
using namespace SLCompute::complex;

bool Functionality_Tests::Setup(Settings test_settings) {
    test_size = test_settings.test_size;

    ProgramController::ProgramSettings settings{};

    Log(0, "Functionality_Tests: Create program controllers.");
    m_program_t1 = ProgramController::Create(settings);

    m_program_t2 = ProgramController::Create(settings);

    m_program_t3 = ProgramController::Create(settings);

    return true;
}

bool Functionality_Tests::Run() {
    bool res = true;
    res &= Create_Test_Pools();
    res &= Basic_Dynamic_Functionality_Test();
    res &= Cross_Pool_Test_Static_Res();
    res &= Cross_Pool_Test_Dynamic_Res();
    return res;
}

bool Functionality_Tests::Dispose() {
    Log(0, "Functionality_Tests: Dispose program controllers.");
    ProgramController::DisposeProgram(m_program_t1);
    ProgramController::DisposeProgram(m_program_t2);
    ProgramController::DisposeProgram(m_program_t3);
    return true;
}



bool Functionality_Tests::Create_Test_Pools() {
    ProgramController::PoolSettings pool_settings_dynamic{};
    pool_settings_dynamic.x_size = test_size;
    pool_settings_dynamic.type = PoolType::Dynamic;

    ProgramController::PoolSettings pool_settings_static{};
    pool_settings_static.x_size = test_size;
    pool_settings_static.type = PoolType::Static;

    Log(0, "Functionality_Tests: Create Pools.");

    m_t1_dynamic_pool_instance_1 = ProgramController::CreatePool(m_program_t1, pool_settings_dynamic);


    m_t2_static_pool_instance_1 = ProgramController::CreatePool(m_program_t2, pool_settings_static);
    m_t2_dynamic_pool_instance_2 = ProgramController::CreatePool(m_program_t2, pool_settings_dynamic);

    m_t3_static_pool_instance_1 = ProgramController::CreatePool(m_program_t3, pool_settings_static);
    m_t3_dynamic_pool_instance_2 = ProgramController::CreatePool(m_program_t3, pool_settings_dynamic);


    return true;
}

bool Functionality_Tests::Basic_Dynamic_Functionality_Test() {

    //printf("Functionality_Tests: Test compute buffer engine.\n");
    //m_t1_dynamic_pool_instance_1->Test_Buffer_Engine(9, 10);
    //m_t1_dynamic_pool_instance_1->Test_Buffer_Engine(11, 10);
    //m_t1_dynamic_pool_instance_1->Test_Buffer_Engine(30, 10);



    auto rand_in_1 = get_random_complex_vec(test_size);
    auto rand_in_2 = get_random_complex_vec(test_size);
    auto res_reference = zero_complex_vec(test_size);


    //Log(0, "Basic_Functionality_Test: Create Complex 1.");
    SL_Complex complex_buf_1 = m_t1_dynamic_pool_instance_1->Get_Complex(rand_in_1);
    //Log(0, "Basic_Functionality_Test: Create Complex 2.");
    SL_Complex complex_buf_2 = m_t1_dynamic_pool_instance_1->Get_Complex(rand_in_2);
    //Log(0, "Basic_Functionality_Test: Create Complex res.");
    SL_Complex complex_buf_res = m_t1_dynamic_pool_instance_1->Get_Complex(zero_complex_vec(test_size));

    //Log(0, "Basic_Functionality_Test: Start program controller.");
    ProgramController::Start(m_program_t1);

    //Log(0, "Basic_Functionality_Test: Execute program kernel function.");
    complex::slc_complex_add(complex_buf_res, complex_buf_1, complex_buf_2);

    //Log(0, "Basic_Functionality_Test: Extract data.");
    std::vector<Complex> res_buf = m_t1_dynamic_pool_instance_1->Extract_Complex(complex_buf_res);


    for (int i = 0; i < test_size; i++) {
        res_reference[i] = {rand_in_1[i].real + rand_in_2[i].real, rand_in_1[i].imaginary + rand_in_2[i].imaginary};
    }

    if (complex_vector_equal(res_reference, res_buf)) {
        Log(0, "Basic_Functionality_Test: Success! value: { %f, %f }, ...", res_buf[0].real, res_buf[0].imaginary);
        return true;
    }
    else {
        Log(0, "Basic_Functionality_Test: Failed!");
        print_complex_vecs(1, res_reference, res_buf);
        return false;
    }
}


bool Functionality_Tests::Cross_Pool_Test_Static_Res() {

    auto rand_in_1 = get_random_complex_vec(test_size);
    auto rand_in_2 = get_random_complex_vec(test_size);
    auto res_reference = zero_complex_vec(test_size);

    //Log(0, "Cross_Pool_Test_Static_Res: Create Dynamic Complex 1.");
    SL_Complex complex_buf_1 = m_t2_dynamic_pool_instance_2->Get_Complex(rand_in_1);
    //Log(0, "Cross_Pool_Test_Static_Res: Create Static Complex 2.");
    SL_Complex complex_buf_2 = m_t2_static_pool_instance_1->Get_Complex(rand_in_2);
    //Log(0, "Cross_Pool_Test_Static_Res: Create Static Complex res.");
    SL_Complex complex_buf_res = m_t2_static_pool_instance_1->Get_Complex(zero_complex_vec(test_size));


    //Log(0, "Cross_Pool_Test_Static_Res: Start program controller.");
    ProgramController::Start(m_program_t2);

    //Log(0, "Cross_Pool_Test_Static_Res: Execute program kernel function.");
    complex::slc_complex_add(complex_buf_res, complex_buf_1, complex_buf_2);

    //Log(0, "Cross_Pool_Test_Static_Res: Extract data.");
    std::vector<Complex> res_buf = m_t2_static_pool_instance_1->Extract_Complex(complex_buf_res);

    for (int i = 0; i < test_size; i++) {
        res_reference[i] = {rand_in_1[i].real + rand_in_2[i].real, rand_in_1[i].imaginary + rand_in_2[i].imaginary};
    }

    if (complex_vector_equal(res_reference, res_buf)) {
        Log(0, "Cross_Pool_Test_Static_Res: Success! value: { %f, %f }, ...", res_buf[0].real, res_buf[0].imaginary);
        return true;
    }
    else {
        Log(0, "Cross_Pool_Test_Static_Res: Failed!");
        print_complex_vecs(1, res_reference, res_buf);
        return false;
    }
}

bool Functionality_Tests::Cross_Pool_Test_Dynamic_Res() {
    auto rand_in_1 = get_random_complex_vec(test_size);
    auto rand_in_2 = get_random_complex_vec(test_size);
    auto rand_in_2_float = get_random_float_vec(test_size);
    auto res_reference = zero_complex_vec(test_size);


    //Log(0, "Cross_Pool_Test_Dynamic_Res: Create Static Complex 1.");
    SL_Complex complex_buf_1 = m_t3_static_pool_instance_1->Get_Complex(rand_in_1);
    //Log(0, "Cross_Pool_Test_Dynamic_Res: Create Dynamic Complex 2.");
    //SL_Complex complex_buf_2 = m_t3_dynamic_pool_instance_2->Get_Complex(rand_in_2);
    SL_Float float_buf_2 = m_t3_dynamic_pool_instance_2->Get_Float(rand_in_2_float);
    //Log(0, "Cross_Pool_Test_Dynamic_Res: Create Dynamic Complex res.");
    SL_Complex complex_buf_res = m_t3_dynamic_pool_instance_2->Get_Complex(zero_complex_vec(test_size));

    //Log(0, "Cross_Pool_Test_Dynamic_Res: Start program controller.");
    ProgramController::Start(m_program_t3);

    //Log(0, "Cross_Pool_Test_Dynamic_Res: Execute program kernel function.");
    //complex::slc_complex_add(complex_buf_res, complex_buf_1, complex_buf_2);
    complex::slc_complex_add_real(complex_buf_res, complex_buf_1, float_buf_2);

    //Log(0, "Cross_Pool_Test_Dynamic_Res: Extract data.");
    std::vector<Complex> res_buf = m_t3_dynamic_pool_instance_2->Extract_Complex(complex_buf_res);

    for (int i = 0; i < test_size; i++) {
        //res_reference[i] = {rand_in_1[i].real + rand_in_2[i].real, rand_in_1[i].imaginary + rand_in_2[i].imaginary};
        res_reference[i] = {rand_in_1[i].real + rand_in_2_float[i], rand_in_1[i].imaginary};
    }

    if (complex_vector_equal(res_reference, res_buf)) {
        Log(0, "Cross_Pool_Test_Dynamic_Res: PASSED! value: { %f, %f }, ...", res_buf[0].real, res_buf[0].imaginary);
        return true;
    }
    else {
        Log(0, "Cross_Pool_Test_Dynamic_Res: FAILED!");
        print_complex_vecs(1, res_reference, res_buf);
        return false;
    }
}

