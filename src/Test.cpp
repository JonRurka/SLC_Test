//
// Created by jon on 11/25/26.
//

#include "Test.h"

#include <iterator>
#include <sstream>
#include <stdarg.h>
#include <cstdio>

#define MESSAGE_BUFFER_SIZE (9 * 1024)

void Test::Init_RND() {
    dist = std::uniform_real_distribution<float>(-1.0f, 1.0f);
}

bool Test::float_equal(float a, float b) {
    if (a == b) return true;  // exact equality, also handles inf == inf
    if (std::isnan(a) || std::isnan(b)) return false;
    constexpr float atol = 1e-5f;
    constexpr float rtol = 5e-3f;
    return std::abs(a - b) <= atol + rtol * std::max(std::abs(a), std::abs(b));
}

bool Test::float_vec_equal(const std::vector<float>& a, const std::vector<float>& b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (size_t i = 0; i < a.size(); i++) {
        if (!float_equal(a[i], b[i])) {
            return false;
        }
    }
    return true;
}

bool Test::complex_equal(const Complex a, const Complex b) {
    if (a.real == b.real && a.imaginary == b.imaginary) return true;
    if (std::isnan(a.real) || std::isnan(b.real) || std::isnan(a.imaginary) || std::isnan(b.imaginary)) return false;
    // Scale tolerance by the dominant component of the complex number, not each component in isolation.
    // Near-pole functions (csc, cot) produce { small, large } pairs where the small component has
    // high relative error due to catastrophic cancellation — it must be compared against the full magnitude.
    constexpr float atol = 1e-5f;
    constexpr float rtol = 5e-3f;
    float scale = std::max({std::abs(a.real), std::abs(a.imaginary), std::abs(b.real), std::abs(b.imaginary)});
    float threshold = atol + rtol * scale;
    return std::abs(a.real - b.real) <= threshold && std::abs(a.imaginary - b.imaginary) <= threshold;
}

bool Test::complex_vector_equal(const std::vector<Complex>& a, const std::vector<Complex>& b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (size_t i = 0; i < a.size(); i++) {
        if (!complex_equal(a[i], b[i])) {
            return false;
        }
    }
    return true;
}

std::string Test::test_result(bool res) {
    if (res) return "Successful";
    return "Failed";
}

float Test::get_random_float(float scale) {
    return dist(rng) * scale;
}

Complex Test::get_random_complex(float scale) {
    return Complex{get_random_float(scale), get_random_float(scale)};
}

std::vector<float> Test::get_random_float_vec(size_t size, float scale) {

    std::vector<float> result;
    result.reserve(size);
    for (size_t i = 0; i < size; ++i)
        result.push_back(get_random_float(scale));

    return result;
}

std::vector<Complex> Test::get_random_complex_vec(size_t size, float scale) {
    std::vector<Complex> result;
    result.reserve(size);
    for (size_t i = 0; i < size; ++i)
        result.push_back(get_random_complex(scale));

    return result;
}

std::vector<Complex>  Test::fill_complex_vec(size_t size, Complex val) {
    std::vector<Complex> result;
    result.reserve(size);
    for (size_t i = 0; i < size; ++i)
        result.push_back(val);
    return result;
}

std::vector<Complex>  Test::zero_complex_vec(size_t size) {
    return fill_complex_vec(size, {0.0f, 0.0f});
}

std::vector<Complex>  Test::one_complex_vec(size_t size) {
    return fill_complex_vec(size, {1.0f, 0.0f});
}

void Test::print_complex_vecs(int tab, const std::vector<Complex>& a, const std::vector<Complex>& b) {
    if (a.size() != b.size()) {
        Log(tab, "Vectors not equal size: %d != %d", a.size(), b.size());
        return;
    }

    for (size_t i = 0; i < a.size(); i++) {
        if (complex_equal(a[i], b[i])) {
            //Log(tab, "{ %f, %f } == { %f, %f }", a[i].real, a[i].imaginary, b[i].real, b[i].imaginary);
        }
        else {
            Log(tab, "{ %f, %f } != { %f, %f }", a[i].real, a[i].imaginary, b[i].real, b[i].imaginary);
        }
    }
}

void Test::print_float_vecs(int tab, const std::vector<float>& a, const std::vector<float>& b) {
    if (a.size() != b.size()) {
        Log(tab, "Vectors not equal size: %d != %d", a.size(), b.size());
        return;
    }

    for (size_t i = 0; i < a.size(); i++) {
        if (float_equal(a[i], b[i])) {
            //Log(tab, "%f == %f", a[i], b[i]);
        }
        else {
            Log(tab, "%f != %f", a[i], b[i]);
        }
    }

}

time_point Test::get_time() {
    auto t = std::chrono::high_resolution_clock::now();
    return t;
}

double Test::get_duration(time_point start, time_point end) {
    return std::chrono::duration<double>(end - start).count();
}

void Test::Log(int tab, const std::string format, ...) {

    char buffer[MESSAGE_BUFFER_SIZE];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format.c_str(), args);
    va_end(args);
    std::string message = std::string(buffer);

    std::string tab_str = "";
    for (int i = 0; i < (base_tab_lvl + tab); i++) {
        tab_str += "\t";
    }

    printf("%s%s\n", tab_str.c_str(), message.c_str());
}