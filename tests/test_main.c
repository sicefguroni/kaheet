#include <stdio.h>

/* Each test file exposes one `int test_<module>(void)` that returns its failure count. */
int test_event_queue(void);
int test_csv(void);
int test_scoring(void);
int test_leaderboard(void);

int main(void) {
    int failures = 0;

    failures += test_event_queue();
    failures += test_csv();
    failures += test_scoring();
    failures += test_leaderboard();

    if (failures != 0) {
        fprintf(stderr, "%d check(s) failed\n", failures);
        return 1;
    }

    printf("All tests passed.\n");
    return 0;
}
