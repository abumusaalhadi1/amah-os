int sum_of_three(int arg1, int arg2, int arg3)
{
    return arg1 + arg2 + arg3;
}

int multiply_two(int a, int b)
{
    return a * b;
}

int is_even(int number)
{
    return (number & 1) == 0;
}

/* Store test results in memory for verification */
volatile int test_sum_result;
volatile int test_multiply_result;
volatile int test_even_result;
volatile int test_odd_result;

void kmain(void)
{
    test_sum_result = sum_of_three(1, 2, 3);
    test_multiply_result = multiply_two(4, 5);
    test_even_result = is_even(8);
    test_odd_result = is_even(7);

    while (1)
    {
        /* Keep the kernel running */
    }
}