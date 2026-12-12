#include <stdio.h>

/* Each test file exposes one `int test_<module>(void)` that returns its failure count. */
int test_event_queue(void);
int test_state(void);
int test_csv(void);
int test_scoring(void);
int test_protocol(void);

int main(void) {
    int failures = 0;

    failures += test_event_queue();
    failures += test_state();
    failures += test_csv();
    failures += test_scoring();
    failures += test_protocol();

    if (failures != 0) {
        fprintf(stderr, "%d check(s) failed\n", failures);
        return 1;
    }

    printf("All tests passed.\n");
    return 0;
}
