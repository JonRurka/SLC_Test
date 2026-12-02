#include <gsl/gsl_sf_bessel.h>
#include <iostream>

#include "Test_Driver.h"

int main() {
    double x = 5.0;
    std::cout << "J0(" << x << ") = " << gsl_sf_bessel_J0(x) << '\n';

    Test_Driver tests;

    tests.Global_Setup();
    tests.Run_Tests();

    return 0;
}

