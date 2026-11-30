#include "../drivers/framebuffer.h"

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

    fb_clear();

    fb_set_colour(15, 0);
    fb_move(0, 0);
    fb_write("Operating Systems - Task 3", 26);

    fb_move(0, 2);
    fb_write("Framebuffer driver working!", 27);

    fb_move(0, 4);
    fb_write("Task 2 results:", 15);

    fb_move(0, 5);
    fb_write("Sum: ", 5);
    fb_write_number(test_sum_result);

    fb_move(0, 6);
    fb_write("Multiplication: ", 16);
    fb_write_number(test_multiply_result);

    fb_move(0, 7);
    fb_write("8 is even: ", 11);
    fb_write_number(test_even_result);

    fb_move(0, 8);
    fb_write("7 is even: ", 11);
    fb_write_number(test_odd_result);

    fb_set_colour(14, 0);
    fb_move(0, 10);
    fb_write("Colour test: different colour", 29);

    fb_set_colour(15, 0);
    fb_move(5, 12);
    fb_write("Cursor position test", 20);


    fb_move(0, 20);
    fb_write("Scrolling test:\n", 16);
    fb_write("Line 1\n", 7);
    fb_write("Line 2\n", 7);
    fb_write("Line 3\n", 7);
    fb_write("Line 4\n", 7);
    fb_write("Line 5", 6);

    while (1)
    {
        /* Keep the kernel running */
    }
}
