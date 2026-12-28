#include "rustic.h"

int main(void) {
    long result = 81;

    if (rustic_eval_expression("let x=3; fn f(){x}; {let x=7; f()}", &result) != RUSTIC_OK || result != 3) {
        return 1;
    }
    result = 81;
    if (rustic_eval_expression("fn f(){missing}; f()", &result) != RUSTIC_ERR_UNDEFINED_IDENTIFIER || result != 81) {
        return 2;
    }
    if (rustic_eval_expression("let x=3; fn f(){x=x+1; x}; {let x=7; f()}; x", &result) != RUSTIC_OK || result != 4) {
        return 3;
    }
    if (rustic_eval_expression("9", &result) != RUSTIC_OK || result != 9) {
        return 4;
    }
    return 0;
}
