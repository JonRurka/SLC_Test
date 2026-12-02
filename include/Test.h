//
// Created by jon on 11/25/26.
//

#ifndef SLC_TEST_TEST_H
#define SLC_TEST_TEST_H

#include <cmath>
#include <string>
#include <random>
#include <chrono>
#include <SLC_Structures.h>

#ifndef do_test_1
#define do_test_1(_namespace_, _gsl_res_type_, _res_, _extract_, _convert_, _equal_, _print_, _func_, _p1_)                                                \
{                                                                                       \
auto slc_t1 = get_time(); \
_namespace_::slc_##_func_ (_res_, m_##_p1_[1]);                                      \
auto res_sl_buf = m_pool->_extract_ (_res_);                                \
auto slc_t2 = get_time(); \
std::vector<_gsl_res_type_> t_res;                                                         \
t_res.reserve(test_size);                                                               \
auto gsl_t1 = get_time(); \
for (int i = 0; i < test_size; i++) {                                                   \
t_res.push_back(gsl_##_func_ (m_##_p1_##_gsl_cpu[1][i]));                                \
}                                                                                       \
auto gsl_t2 = get_time(); \
auto res_gsl_buf = _convert_(t_res);                                            \
bool test_passed = _equal_(res_sl_buf, res_gsl_buf);                       \
if (test_passed) {                                                                      \
Log(0, "slc_" #_func_ ": PASSED (%lf vs %lf seconds)", get_duration(slc_t2, slc_t1), get_duration(gsl_t2, gsl_t1));     \
/*_print_(1, res_sl_buf, res_gsl_buf);*/                                         \
}                                                                                       \
else {                                                                                  \
Log(0, "slc_" #_func_ ": FAILED");                                                      \
_print_(1, res_sl_buf, res_gsl_buf);                                         \
}                                                                                       \
total_passed &= test_passed;                                                            \
}
#endif

#ifndef do_test_2
#define do_test_2(_namespace_, _gsl_res_type_, _res_, _extract_, _convert_, _equal_, _print_, _func_, _p1_, _p2_)    \
{                                                                                       \
auto slc_t1 = get_time(); \
_namespace_::slc_##_func_ (_res_, m_##_p1_[1], m_##_p2_[2]);                                      \
auto res_sl_buf = m_pool->_extract_ (_res_);                                \
auto slc_t2 = get_time(); \
std::vector<_gsl_res_type_> t_res;                                                         \
t_res.reserve(test_size);                                                               \
auto gsl_t1 = get_time(); \
for (int i = 0; i < test_size; i++) {                                                   \
t_res.push_back(gsl_##_func_ (m_##_p1_##_gsl_cpu[1][i], m_##_p2_##_gsl_cpu[2][i]));                                \
}                                                                                       \
auto gsl_t2 = get_time(); \
auto res_gsl_buf = _convert_(t_res);                                            \
bool test_passed = _equal_(res_sl_buf, res_gsl_buf);                       \
if (test_passed) {                                                                      \
Log(0, "slc_" #_func_ ": PASSED (%lf vs %lf seconds)", get_duration(slc_t2, slc_t1), get_duration(gsl_t2, gsl_t1));     \
/*_print_(1, res_sl_buf, res_gsl_buf);*/                                         \
}                                                                                       \
else {                                                                                  \
Log(0, "slc_" #_func_ ": FAILED");                                                      \
_print_(1, res_sl_buf, res_gsl_buf);                                         \
}                                                                                       \
total_passed &= test_passed;                                                            \
}
#endif

#ifndef do_test_3
#define do_test_3(_namespace_, _gsl_res_type_, _res_, _extract_, _convert_, _equal_, _print_, _func_, _p1_, _p2_, _p3_)                                                \
{                                                                                       \
auto slc_t1 = get_time(); \
_namespace_::slc_##_func_ (_res_, m_##_p1_[1], m_##_p2_[2], m_##_p3_[3]);                                      \
auto res_sl_buf = m_pool->_extract_ (_res_);                                \
auto slc_t2 = get_time(); \
std::vector<_gsl_res_type_> t_res;                                                         \
t_res.reserve(test_size);                                                               \
auto gsl_t1 = get_time(); \
for (int i = 0; i < test_size; i++) {                                                   \
t_res.push_back(gsl_##_func_ (m_##_p1_##_gsl_cpu[1][i], m_##_p2_##_gsl_cpu[2][i]), m_##_p3_##_gsl_cpu[3][i]));                                \
}                                                                                       \
auto gsl_t2 = get_time(); \
auto res_gsl_buf = _convert_(t_res);                                            \
bool test_passed = _equal_(res_sl_buf, res_gsl_buf);                       \
if (test_passed) {                                                                      \
Log(0, "slc_" #_func_ ": PASSED (%lf vs %lf seconds)", get_duration(slc_t2, slc_t1), get_duration(gsl_t2, gsl_t1));     \
/*_print_(1, res_sl_buf, res_gsl_buf);*/                                         \
}                                                                                       \
else {                                                                                  \
Log(0, "slc_" #_func_ ": FAILED");                                                      \
_print_(1, res_sl_buf, res_gsl_buf);                                         \
}                                                                                       \
total_passed &= test_passed;                                                            \
}
#endif

#ifndef do_test_4
#define do_test_4(_namespace_, _gsl_res_type_, _res_, _extract_, _convert_, _equal_, _print_, _func_, _p1_, _p2_, _p3_, _p4_)                                                \
{                                                                                       \
auto slc_t1 = get_time(); \
_namespace_::slc_##_func_ (_res_, m_##_p1_[1], m_##_p2_[2], m_##_p3_[3], m_##_p4_[4]);                                      \
auto res_sl_buf = m_pool->_extract_ (_res_);                                \
auto slc_t2 = get_time(); \
std::vector<_gsl_res_type_> t_res;                                                         \
t_res.reserve(test_size);                                                               \
auto gsl_t1 = get_time(); \
for (int i = 0; i < test_size; i++) {                                                   \
t_res.push_back(gsl_##_func_ (m_##_p1_##_gsl_cpu[1][i], m_##_p2_##_gsl_cpu[2][i]), m_##_p3_##_gsl_cpu[3][i], , m_##_p4_##_gsl_cpu[4][i]));                                \
}                                                                                       \
auto gsl_t2 = get_time(); \
auto res_gsl_buf = _convert_(t_res);                                            \
bool test_passed = _equal_(res_sl_buf, res_gsl_buf);                       \
if (test_passed) {                                                                      \
Log(0, "slc_" #_func_ ": PASSED (%lf vs %lf seconds)", get_duration(slc_t2, slc_t1), get_duration(gsl_t2, gsl_t1));     \
/*_print_(1, res_sl_buf, res_gsl_buf);*/                                         \
}                                                                                       \
else {                                                                                  \
Log(0, "slc_" #_func_ ": FAILED");                                                      \
_print_(1, res_sl_buf, res_gsl_buf);                                         \
}                                                                                       \
total_passed &= test_passed;                                                            \
}
#endif


using namespace SLCompute;

typedef std::chrono::time_point<std::chrono::system_clock> time_point;

class Test {
public:


    struct Settings {
        size_t test_size;
        PoolType pool_type;
    };

    virtual ~Test() = default;

    virtual std::string Name() = 0;

    virtual bool Setup(Settings) = 0;
    virtual bool Run() = 0;
    virtual bool Dispose() = 0;

    static void Init_RND();

    static bool float_equal(float a, float b);
    static bool float_vec_equal(const std::vector<float>& a, const std::vector<float>& b);
    static bool complex_equal(const Complex a, const Complex b);
    static bool complex_vector_equal(const std::vector<Complex>& a, const std::vector<Complex>& b);
    static std::string test_result(bool res);
    static float get_random_float(float scale = 1.0f);
    static Complex get_random_complex(float scale = 1.0f);
    static std::vector<float> get_random_float_vec(size_t size, float scale = 1.0f);
    static std::vector<Complex> get_random_complex_vec(size_t size, float scale = 1.0f);
    static std::vector<Complex> fill_complex_vec(size_t size, Complex val);
    static std::vector<Complex> zero_complex_vec(size_t size);
    static std::vector<Complex> one_complex_vec(size_t size);

    static void print_complex_vecs(int tab, const std::vector<Complex>& complex_vec_1, const std::vector<Complex>& complex_vec_2);
    static void print_float_vecs(int tab, const std::vector<float>& vec_1, const std::vector<float>& vec_2);

    static time_point get_time();
    static double get_duration(time_point start, time_point end);

protected:

    static void Log(int tab, const std::string format, ...);

private:
    inline static std::mt19937 rng{std::random_device{}()};
    inline static std::uniform_real_distribution<float> dist;

    inline static int base_tab_lvl {2};

};


#endif //SLC_TEST_TEST_H
